(function () {
  var repo = 'https://github.com/IronWillInteractive/GameEngineTestBed';
  var branch = 'main';
  document.querySelectorAll('[data-legal-raw]').forEach(function (a) {
    var name = a.getAttribute('data-legal-raw');
    if (!name) return;
    var path = 'docs/legal/' + name;
    a.href = repo + '/blob/' + branch + '/' + path;
    a.target = '_blank';
    a.rel = 'noopener noreferrer';
  });
})();