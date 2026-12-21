#!/usr/bin/env python3
"""Rewrite C++ sources onto the TacT 2.0 string-topic API."""

from __future__ import annotations

import re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]

TOPIC = r'(?:tact::)?Topic<"([^"]+)">'

REPLACERS = [
    (re.compile(rf'(?:tact::)?InputTrigger<\s*{TOPIC}\s*>'), r'tact::Listen<"\1">'),
    (re.compile(rf'(?:tact::)?SignalTrigger\b'), 'tact::Signal'),
    (re.compile(rf'(?:tact::)?InPort<\s*([^,<>]+),\s*{TOPIC}\s*>'), r'tact::InPort<\1, "\2">'),
    (re.compile(rf'(?:tact::)?OutPort<\s*([^,<>]+),\s*{TOPIC}\s*>'), r'tact::OutPort<\1, "\2">'),
    (re.compile(rf'(?:tact::)?RequestPort<\s*([^,<>]+),\s*{TOPIC}\s*>'), r'tact::RequestPort<\1, "\2">'),
    (re.compile(rf'(?:tact::)?ResponsePort<\s*([^,<>]+),\s*{TOPIC}\s*>'), r'tact::ResponsePort<\1, "\2">'),
    (
        re.compile(r'this->Port::(?:template\s+)?send<\s*' + TOPIC + r'\s*>'),
        r'send<"\1">',
    ),
    (
        re.compile(r'this->Port::(?:template\s+)?get<\s*' + TOPIC + r'\s*>'),
        r'get<"\1">',
    ),
    (
        re.compile(r'this->Port::(?:template\s+)?handle<\s*' + TOPIC + r'\s*>'),
        r'handle<"\1">',
    ),
    (
        re.compile(r'this->Port::(?:template\s+)?deliver<\s*' + TOPIC + r'\s*>'),
        r'deliver<"\1">',
    ),
    (
        re.compile(r'this->Port::(?:template\s+)?take<\s*' + TOPIC + r'\s*>'),
        r'take<"\1">',
    ),
    (re.compile(r'CREATE_GLOBAL_BUS\s*\(([^)]+)\)'), r'InitBus(\1)'),
    (re.compile(r'CREATE_LOCAL_BUS\s*\(([^)]+)\)'), r'InitBus(\1)'),
    (re.compile(rf'{TOPIC}'), r'tact::Topic<"\1">'),  # normalize leftover Topic
]


def rewrite_fanout_selector(text: str) -> str:
    def topics_to_strings(match: re.Match[str]) -> str:
        head, body = match.group(1), match.group(2)
        body = re.sub(TOPIC, r'"\1"', body)
        return head + body + '>'

    text = re.sub(
        r'(tact::DataFanout<)([^>]+)>',
        topics_to_strings,
        text,
    )
    text = re.sub(
        r'(tact::DataSelector<)([^>]+)>',
        topics_to_strings,
        text,
    )
    text = re.sub(
        r'(tact::Server<)([^>]+)>',
        topics_to_strings,
        text,
    )
    return text


def migrate(path: Path) -> bool:
    original = path.read_text()
    text = original
    text = rewrite_fanout_selector(text)
    for pattern, repl in REPLACERS:
        text = pattern.sub(repl, text)
    if text != original:
        path.write_text(text)
        return True
    return False


def main() -> None:
    changed = []
    for folder in ('examples', 'tests'):
        for path in (ROOT / folder).rglob('*'):
            if path.suffix in {'.hpp', '.cpp', '.h'}:
                if migrate(path):
                    changed.append(path.relative_to(ROOT))
    print('\n'.join(str(p) for p in changed) or 'no files changed')


if __name__ == '__main__':
    main()
