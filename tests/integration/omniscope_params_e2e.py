"""通过 OmniScope Host 注册、发送调参命令并核对运行中生效。"""

import json
import queue
import socket
import subprocess
import sys
import tempfile
import threading
import time
import uuid
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "third_party/OmniScope/host"))
from rdbg.net.control import RobotClient


def receive(sock, predicate, description, retry=None):
    """在固定截止时间内等待指定的 UDP JSON 消息。"""
    deadline = time.monotonic() + 5
    sock.settimeout(0.2)
    while time.monotonic() < deadline:
        if retry:
            retry()
        try:
            data = json.loads(sock.recv(65535))
        except (TimeoutError, ValueError):
            continue
        result = predicate(data)
        if result:
            return result
    raise AssertionError(f"等待超时：{description}")


def check_session(executable, config, update):
    """启动一次应用，验证默认值，可选地验证在线修改及拒绝路径。"""
    with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as ack, socket.socket(
        socket.AF_INET, socket.SOCK_DGRAM
    ) as logs:
        ack.bind(("127.0.0.1", 0))
        logs.bind(("127.0.0.1", 0))
        with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as probe:
            probe.bind(("127.0.0.1", 0))
            control = probe.getsockname()[1]
        ip = "127.0.0.1"
        client = RobotClient(
            str(uuid.uuid4()), "tact-e2e", logs.getsockname()[1], ack.getsockname()[1]
        )
        try:
            with subprocess.Popen(
                [executable, str(config), str(control)],
                stdin=subprocess.PIPE,
                stdout=subprocess.PIPE,
                text=True,
            ) as app:
                samples = queue.Queue()

                def read_samples():
                    for line in app.stdout:
                        if line.startswith("applied="):
                            samples.put(int(line.split("=", 1)[1]))

                reader = threading.Thread(target=read_samples)
                reader.start()
                try:
                    assert samples.get(timeout=5) == 1
                    if update:
                        receive(
                            ack,
                            lambda msg: msg.get("type") == "register_ack",
                            "Host 注册",
                            lambda: client.register(ip, control),
                        )
                        for request_id, value, expected in (
                            ("first", 4, True),
                            ("bad", 99, False),
                            ("again", 7, True),
                        ):
                            client.head_alive(ip, control)
                            client.send_json(
                                ip, control,
                                dict(cmd="tact.param.set", request_id=request_id,
                                     group="gain", field="value", value=value),
                            )

                            def match(packet):
                                try:
                                    reply = json.loads(packet.get("msg", ""))
                                except ValueError:
                                    return None
                                return reply if reply.get("request_id") == request_id else None

                            reply = receive(logs, match, request_id)
                            assert reply["ok"] is expected, reply
                            if expected:
                                assert reply["value"] == value, reply
                                assert samples.get(timeout=5) == value
                            else:
                                assert reply["error"] == "invalid_value", reply
                                assert samples.empty()
                        # 在控制队列有积压时退出，验证有界轮询允许 spin 回收。
                        for number in range(256):
                            client.send_json(
                                ip, control,
                                dict(cmd="tact.param.set", request_id=f"stop-{number}",
                                     group="gain", field="value", value=7),
                            )
                finally:
                    app.stdin.close()
                    try:
                        app.wait(timeout=5)
                    except subprocess.TimeoutExpired:
                        app.kill()
                        app.wait()
                        raise
                    finally:
                        reader.join(timeout=5)
                assert app.returncode == 0
        finally:
            client.close()


def main():
    with tempfile.TemporaryDirectory() as tmp:
        config = Path(tmp) / "parameters.yaml"
        config.write_text("gain: 1\n", encoding="utf-8")
        check_session(sys.argv[1], config, update=True)
        assert config.read_text(encoding="utf-8") == "gain: 1\n"
        check_session(sys.argv[1], config, update=False)
        print("OmniScope JSON 热调参、拒绝非法写入与重启恢复均通过")


if __name__ == "__main__":
    main()
