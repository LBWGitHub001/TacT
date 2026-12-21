(function () {
  const storageKey = 'tact-learn-progress';

  function sourceOf(block) {
    const fallback = block.parentElement?.querySelector('.copy-fallback');
    if (fallback) return fallback.value;
    return block.innerText;
  }

  document.querySelectorAll('[data-copy]').forEach((button) => {
    button.addEventListener('click', async () => {
      const root = button.closest('.code-block');
      const pre = root?.querySelector('pre.example-code');
      const text = pre ? sourceOf(pre) : '';
      try {
        await navigator.clipboard.writeText(text);
        button.textContent = '已复制';
      } catch (error) {
        const box = root?.querySelector('.copy-fallback');
        if (box) {
          box.hidden = false;
          box.focus();
          box.select();
        }
        button.textContent = '请手动复制';
      }
    });
  });

  document.querySelectorAll('[data-timeline]').forEach((list) => {
    const items = [...list.children];
    if (!items.length) return;
    const controls = list.previousElementSibling;
    if (!controls || !controls.classList.contains('timeline-controls')) return;
    controls.hidden = false;
    let index = 0;
    function paint() {
      list.dataset.step = String(index);
      items.forEach((item, i) => {
        item.classList.toggle('is-current', i === index);
        item.classList.toggle('is-past', i < index);
      });
    }
    controls.querySelector('[data-prev]')?.addEventListener('click', () => {
      index = Math.max(0, index - 1);
      paint();
    });
    controls.querySelector('[data-next]')?.addEventListener('click', () => {
      index = Math.min(items.length - 1, index + 1);
      paint();
    });
    controls.querySelector('[data-reset]')?.addEventListener('click', () => {
      index = 0;
      paint();
    });
    paint();
  });

  function loadProgress() {
    try {
      return JSON.parse(localStorage.getItem(storageKey) || '{}');
    } catch (error) {
      return {};
    }
  }

  function saveProgress(data) {
    try {
      localStorage.setItem(storageKey, JSON.stringify(data));
    } catch (error) {
      /* 存储不可用时页面仍可阅读 */
    }
  }

  const mark = document.querySelector('[data-mark-done]');
  if (mark) {
    mark.addEventListener('click', () => {
      const data = loadProgress();
      data[mark.dataset.markDone] = true;
      saveProgress(data);
      mark.textContent = '已记录到本机进度';
    });
  }
  const reset = document.querySelector('[data-reset-progress]');
  if (reset) {
    reset.addEventListener('click', () => {
      saveProgress({});
      reset.textContent = '进度已清除';
    });
  }
  const done = loadProgress();
  document.querySelectorAll('[data-progress-id]').forEach((node) => {
    if (done[node.dataset.progressId]) node.classList.add('is-done');
  });
})();
