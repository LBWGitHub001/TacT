// 静态页面共用本地索引，直接打开文件时也能检索其他章节。
const searchBox = document.querySelector('input');
const results = document.querySelector('#results');
const menu = document.querySelector('#menu');
const navigation = document.querySelector('nav');

/** 根据标题与正文的命中位置排序，优先显示 API 的直接匹配。 */
function showResults() {
  const query = searchBox.value.trim().toLowerCase();
  results.replaceChildren();
  results.hidden = !query;
  if (!query) return;
  const matches = [];
  for (const [url, title, body] of sections) {
    const position = body.toLowerCase().indexOf(query);
    const heading = title.toLowerCase().includes(query);
    if (!heading && position < 0) continue;
    const score =
      (heading ? 0 : 100) +
      (url.match(/^[A-Z]/) ? 20 : 0) +
      Math.min(15, Math.max(0, position) / 50);
    matches.push({ url, title, body, position, score });
  }
  matches.sort((a, b) => a.score - b.score);
  const docsScript = document.querySelector('script[src$="docs.js"]');
  const docsRoot = docsScript
    ? docsScript.getAttribute('src').replace(/docs\.js$/, '')
    : '';
  for (const { url, title, body, position } of matches) {
    const link = document.createElement('a');
    link.href = /^(https?:|\/)/.test(url) ? url : docsRoot + url;
    link.textContent = title;
    const snippet = document.createElement('small');
    const start = Math.max(0, position - 22);
    snippet.textContent = body.slice(start, start + 88);
    link.append(snippet);
    results.append(link);
  }
  if (!matches.length)
    results.textContent = '未找到匹配章节，请尝试类型名或方法名。';
}
searchBox.addEventListener('input', showResults);
searchBox.addEventListener('focus', showResults);
document.addEventListener('keydown', (event) => {
  if (event.isComposing) return;
  if (event.key === '/' && event.target !== searchBox) {
    event.preventDefault();
    searchBox.focus();
  }
  if (event.key === 'Escape') {
    results.hidden = true;
    searchBox.blur();
    navigation.classList.remove('open');
    menu.setAttribute('aria-expanded', 'false');
  }
  if (event.key === 'Enter' && event.target === searchBox && !results.hidden)
    results.querySelector('a')?.click();
});
document.addEventListener('click', (event) => {
  if (event.target !== searchBox) results.hidden = true;
  if (event.target === menu) {
    menu.setAttribute(
      'aria-expanded',
      String(navigation.classList.toggle('open')),
    );
  } else if (!navigation.contains(event.target)) {
    navigation.classList.remove('open');
    menu.setAttribute('aria-expanded', 'false');
  }
});
// 滚动定位使用固定标题栏的下沿，短章节也能保持目录选中状态。
const links = [...document.querySelectorAll('aside a')];
function updateOutline() {
  const current = links
    .filter(
      (link) =>
        document.querySelector(link.hash).getBoundingClientRect().top <= 110,
    )
    .at(-1);
  for (const link of links) link.classList.toggle('active', link === current);
}
document.addEventListener('scroll', updateOutline, { passive: true });
updateOutline();
