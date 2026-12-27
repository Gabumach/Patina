// Chrome 5: about_memory.html. The old browser filled in the numbers before it
// sent the page. Now the page asks for them.

var waiting = {};
var cr = {
  webUIResponse: function(id, ok, answer) {
    if (ok && waiting[id])
      waiting[id](answer);
    delete waiting[id];
  },
};

function formatNumber(str) {
  str += '';
  if (str == '0') {
    return 'N/A ';
  }
  var x = str.split('.');
  var x1 = x[0];
  var x2 = x.length > 1 ? '.' + x[1] : '';
  var regex = /(\d+)(\d{3})/;
  while (regex.test(x1)) {
    x1 = x1.replace(regex, '$1' + ',' + '$2');
  }
  return x1;
}

function handleHelpTooltipMouseOver(event) {
  var el = document.createElement('div');
  el.id = 'helpTooltip';
  el.innerHTML = event.target.getElementsByTagName('div')[0].innerHTML;
  el.style.top = 0;
  el.style.left = 0;
  el.style.visibility = 'hidden';
  document.body.appendChild(el);

  var width = el.offsetWidth;
  var height = el.offsetHeight;

  if (event.pageX - width - 50 + document.body.scrollLeft >= 0 ) {
    el.style.left = (event.pageX - width - 20) + 'px';
  } else {
    el.style.left = (event.pageX + 20) + 'px';
  }


  if (event.pageY - height - 50 + document.body.scrollTop >= 0) {
    el.style.top = (event.pageY - height - 20) + 'px';
  } else {
    el.style.top = (event.pageY + 20) + 'px';
  }

  el.style.visibility = 'visible';
}

function handleHelpTooltipMouseOut(event) {
  var el = document.getElementById('helpTooltip');
  el.parentNode.removeChild(el);
}

function enableHelpTooltips() {
  var helpEls = document.getElementsByClassName('help');

  for (var i = 0, helpEl; helpEl = helpEls[i]; i++) {
    helpEl.onmouseover = handleHelpTooltipMouseOver;
    helpEl.onmouseout = handleHelpTooltipMouseOut;
  }
}

function addNumber(row, value, format) {
  var cell = document.createElement('td');
  cell.className = 'number';
  cell.innerHTML = '<span class="th"></span><span class="k">k</span>';
  cell.firstChild.textContent = format ? formatNumber(value) : value;
  row.appendChild(cell);
}

function addRow(before) {
  var row = document.createElement('tr');
  before.parentNode.insertBefore(row, before);
  return row;
}

function addBrowser(data) {
  var row = addRow(document.getElementById('browsersEnd'));
  row.innerHTML = '<td class="name"><div><strong></strong> <span></span></div></td>';
  row.querySelector('strong').textContent = data.name;
  row.querySelector('span').textContent = data.version;
  var priv = data.ws_priv + data.ws_shareable - data.ws_shared;
  var shared = Math.round(data.ws_shared / data.processes);
  addNumber(row, priv, true);
  addNumber(row, shared, true);
  addNumber(row, priv + shared, true);
  addNumber(row, data.comm_priv, true);
  addNumber(row, data.comm_map, true);
}

var sums = {tot_ws_priv: 0, tot_ws_tot: 0, tot_comm_priv: 0, tot_comm_map: 0};

function addProcess(data) {
  var row = addRow(document.getElementById('processesEnd'));
  row.innerHTML = '<td class="pid"><span class="th"></span></td>' +
      '<td class="name"><div></div></td>';
  row.querySelector('span').textContent = data.pid;
  var name = row.querySelector('.name');
  name.firstChild.textContent = data.name;
  data.titles.forEach(function(title) {
    var div = document.createElement('div');
    div.appendChild(document.createElement('span')).textContent = title;
    name.appendChild(div);
  });
  var priv = data.ws_priv + data.ws_shareable - data.ws_shared;
  var total = data.ws_priv + data.ws_shareable;
  addNumber(row, priv);
  addNumber(row, data.ws_shared);
  addNumber(row, total);
  addNumber(row, data.comm_priv);
  addNumber(row, data.comm_map);
  sums.tot_ws_priv += priv;
  sums.tot_ws_tot += total;
  sums.tot_comm_priv += data.comm_priv;
  sums.tot_comm_map += data.comm_map;
}

document.addEventListener('DOMContentLoaded', function() {
  enableHelpTooltips();
  waiting['memory'] = function(data) {
    data.browsers.forEach(addBrowser);
    data.processes.forEach(addProcess);
    for (var id in sums)
      document.getElementById(id).textContent = sums[id];
    document.getElementById('alone').style.display =
        data.browsers.length == 1 ? '' : 'none';
    document.body.style.visibility = 'visible';
  };
  chrome.send('getMemory', ['memory']);
});
