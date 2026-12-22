// Các hàm hiển thị chỉ đọc ảnh chụp trạng thái do Engine trả về.
export const pages = {
  home: ['Tổng quan', 'LayoutDashboard'], orders: ['Đơn hàng', 'ShoppingBag'],
  queue: ['Hàng đợi xử lý', 'ListOrdered'], products: ['Sản phẩm', 'Package'],
  recent: ['Biến động kho', 'History'], bench: ['Benchmark', 'ChartColumn'],
  data: ['Dữ liệu CSV', 'Database']
}
export const states = ['Chờ hàng', 'Chờ xử lý', 'Hoàn thành', 'Đã hủy']
export const priorities = ['', 'Thường', 'Ưu tiên', 'Khẩn cấp']
export const esc = value => String(value).replaceAll('&','&amp;').replaceAll('<','&lt;')
  .replaceAll('>','&gt;').replaceAll('"','&quot;').replaceAll("'",'&#39;')
export const icon = (name, size=17) => `<svg width="${size}" height="${size}" aria-hidden="true"><use href="/icons.svg#${name}"/></svg>`
export const num = n => Number(n).toLocaleString('vi-VN',{maximumFractionDigits:2})
export const time = n => {
  if (!n) return '<span class="muted">Chưa có</span>'
  const s = String(n)
  return `<time>${s.slice(8,10)}:${s.slice(10)} <span>${s.slice(6,8)}/${s.slice(4,6)}/${s.slice(0,4)}</span></time>`
}
export const action = (op,label,glyph='',style='',id='') =>
  `<button type="button" class="btn ${style}" data-action="${op}" data-id="${esc(id)}">${glyph?icon(glyph):''}${label}</button>`
export const tool = (op,label,glyph,id='') =>
  `<button type="button" class="tool" title="${label}" aria-label="${label}" data-action="${op}" data-id="${esc(id)}">${icon(glyph,18)}</button>`
export const href = (page,id) => `#${page}/${encodeURIComponent(id)}`
export const tag = o => `<span class="tag state${o.state}">${icon(['Clock3','CircleDashed','CircleCheck','CircleX'][o.state],14)}${states[o.state]}</span>`
export const priority = o => `<span class="tag p${o.urgency}">${icon(['','Minus','ChevronUp','ChevronsUp'][o.urgency],14)}${priorities[o.urgency]}</span>`
export const productIcon = p => {
  const types = [['áo','Shirt'],['tai nghe','Headphones'],['bàn phím','Keyboard'],['chuột','Mouse'],['balo','Backpack']]
  const type = types.find(([key]) => p.name.toLowerCase().includes(key))
  return `<span class="thumb">${icon(type?.[1] || 'Box',18)}</span>`
}
const newOrder = () => action('place','Tạo đơn hàng','Plus','primary')
const intake = (id='',cls='') => action('restock','Nhập kho','ArrowDownToLine',cls,id)
const nextBadge = '<span class="next">Tiếp theo</span>'
const count = n => `<span class="count">${num(n)}</span>`
const heading = (title,actions='') => `<div class="heading"><h1>${title}</h1><div class="actions">${actions}</div></div>`
const section = (name,n,link) => `<div class="section"><h2>${name} ${count(n)}</h2><a href="#${link}">Xem tất cả ${icon('ArrowRight',15)}</a></div>`
const idLink = (page,id) => `<a class="code" href="${href(page,id)}">${esc(id)}</a>`
const qty = o => o.lines.reduce((n,line) => n+line.qty,0)
const empty = label => `<div class="empty">${icon('Inbox',26)}${label}</div>`
const table = (headers,rows,cls='',message='Không có kết quả phù hợp') => rows ?
  `<div class="scroll"><table class="${cls}"><thead><tr>${headers.map(h=>`<th class="${h.startsWith('>')?'numeric':''}">${h.replace(/^>/,'')}</th>`).join('')}</tr></thead><tbody>${rows}</tbody></table></div>` : empty(message)

export function sidebar(d,page) {
  const totals = {orders:d.orders.length,queue:d.queue.length,products:d.products.length}
  const nav = keys => keys.map(key => {
    const [label,glyph] = pages[key]
    return `<a href="#${key}" ${key===page?'aria-current="page"':''}>${icon(glyph,18)}${label}
      ${key in totals?`<small>${num(totals[key])}</small>`:''}</a>`
  }).join('')
  return `<a class="brand" href="#home"><img src="/ute.png" alt="HCM-UTE"><span>Quản lý kho</span></a>
    <button class="search" data-action="search">${icon('Search')} Tìm kiếm <kbd>Ctrl+K</kbd></button>
    <nav>${nav(['home'])}<hr><h3>Vận hành</h3>${nav(['orders','queue','products','recent'])}
    <hr><h3>Hệ thống</h3>${nav(['bench','data'])}</nav>
    <div class="bottom"><button data-action="help">${icon('CircleHelp',18)} Hướng dẫn</button></div>`

}

export function toolbar(page,id) {
  return `${tool('menu','Bật tắt thanh bên','PanelLeft')}<span class="divider"></span>
    <span class="crumb">Kho hàng ${icon('ChevronRight',14)}</span>
    <a href="#${page}">${pages[page][0]}</a>${id?icon('ChevronRight',14)+`<b class="mono">${esc(id)}</b>`:''}
    <span class="spacer"></span>
    ${tool('refresh','Làm mới dữ liệu','RefreshCw')}`
}

function orderRows(d,orders,queue,showPlaced) {
  return orders.map(o=>{
    const p = d.product(o.lines[0].id)
    const next = queue && o.id===d.next
    const url = href('orders',o.id)
    return `<tr data-url="${url}" class="${next?'first':''}">
      <td>${idLink('orders',o.id)} ${next?nextBadge:''}</td>
      <td><div class="item">${productIcon(p)}<span class="cut">${esc(p.name)}</span>${o.lines.length>1?`<span class="count">+${o.lines.length-1}</span>`:''}</div><div class="compact">${time(o.deadline)}</div></td>
      <td class="numeric">${num(qty(o))}</td><td>${priority(o)}${queue?'':`<div class="compact">${tag(o)}</div>`}</td>
      <td>${time(o.deadline)}</td>${showPlaced?`<td>${time(o.placed)}</td>`:''}
      ${queue?'':`<td>${tag(o)}</td>`}
      <td class="end">${queue?action('ship','Xuất kho','',next?'small primary':'small',o.id):''}
        ${tool('orderMenu','Thao tác với '+esc(o.id),'Ellipsis',o.id)}</td></tr>`
  }).join('')
}

function orderTable(d,orders,queue=false,showPlaced=false) {
  return table(['Mã đơn','Sản phẩm','>Số lượng','Mức ưu tiên','Hạn giao',...(showPlaced?['Giờ đặt']:[]),...(queue?[]:['Trạng thái']),''],
    orderRows(d,orders,queue,showPlaced),'orders',queue && !d.queue.length?'Không có đơn cần xử lý':'Không có đơn hàng phù hợp')
}

function productTable(rows,recent=false) {
  return table(['Mã SP','Tên sản phẩm','>Tồn kho','>Đã giữ','>Khả dụng','Biến động gần nhất',''],
    rows.map(p=>`<tr data-url="${href('products',p.id)}"><td>${idLink('products',p.id)}</td>
      <td><div class="item">${productIcon(p)}<span class="cut">${esc(p.name)}</span></div><div class="compact">${time(p.changed)}</div></td>
      <td class="numeric">${num(p.stock)}</td><td class="numeric">${num(p.reserved)}</td>
      <td class="numeric ${!p.available?'red':''}">${num(p.available)}</td><td>${time(p.changed)}</td>
      <td class="end">${recent?icon('ChevronRight',16):intake(p.id,'small')}</td></tr>`).join(''),
    'products',recent?'Chưa có biến động kho':'Không có sản phẩm phù hợp')
}

function home(d) {
  const stats = [
    ['Tổng đơn hàng',d.orders.length,'ShoppingBag','orders'],
    ['Chờ xử lý',d.queue.length,'Clock3','queue'],
    ['Chờ hàng',d.orders.filter(o=>o.state===0).length,'PackageOpen','orders?state=0'],
    ['Hoàn thành',d.orders.filter(o=>o.state===2).length,'CircleCheck','orders?state=2']
  ]
  return `${heading('Tổng quan',intake()+newOrder())}
    <div class="stats">${stats.map(([label,val,glyph,link])=>`<a href="#${link}"><span class="device">${icon(glyph,21)}</span><div>${label}<strong>${num(val)}</strong></div></a>`).join('')}</div>
    ${section('Hàng đợi xử lý',d.queue.length,'queue')}
    ${orderTable(d,d.queue.slice(0,5).map(d.order),true)}
    ${section('Biến động kho gần đây',d.recent.length,'recent')}
    ${productTable(d.recent.slice(0,5).map(d.product),true)}`
}

export function listPage(d,page,state) {
  const queue = page==='queue', orders = page==='orders', recent = page==='recent'
  const header = heading(pages[page][0],orders?newOrder():queue?
    action('next','Xem đơn tiếp theo','ListOrdered','primary'):recent?
    action('limit','Giới hạn K = '+num(d.limit),'Settings2'):intake()+action('add','Thêm sản phẩm','Plus','primary'))
  const tabs = orders ? `<div class="tabs">${[-1,1,0,2,3].map(n=>`<a href="#orders${n<0?'':'?state='+n}" class="${n===state?'active':''}">${states[n]||'Tất cả'} ${count(d.orders.filter(o=>n===-1||o.state===n).length)}</a>`).join('')}</div>` : ''
  const hint = queue?'Các đơn đã giữ đủ hàng, xếp theo mức ưu tiên, hạn giao, giờ đặt và mã đơn.':
    recent?'Tối đa K sản phẩm vừa nhập hoặc xuất kho, mới nhất trước.':''
  return header+tabs+(hint?`<p>${hint}</p>`:'')+`<div class="filter"><label>${icon('Search')}
    <input id="filter" type="search" aria-label="Lọc danh sách" placeholder="${queue||orders?'Tìm mã đơn hoặc sản phẩm…':'Tìm mã hoặc tên sản phẩm…'}"></label>
    ${queue||orders?`<select id="priority" aria-label="Lọc mức ưu tiên"><option value="">Tất cả mức ưu tiên</option>${levels()}</select>`:
    '<select id="stock" aria-label="Lọc tồn kho"><option value="">Tất cả tồn kho</option><option value="1">Còn hàng</option><option value="0">Hết hàng khả dụng</option></select>'}</div><div id="results"></div>`
}

export function listing(d,page,state,filter,choice,index) {
  const has = value => value.toLocaleLowerCase('vi').includes(filter.toLocaleLowerCase('vi'))
  const productMatches = p => has(p.id)||has(p.name)
  const orders = page==='orders'||page==='queue'
  let rows
  if (orders) {
    rows = (page==='queue'?d.queue.map(d.order):[...d.orders].reverse())
      .filter(o=>(state<0||state===o.state)&&(!choice||o.urgency===+choice)&&
        (has(o.id)||o.lines.some(l=>productMatches(d.product(l.id)))))
  } else {
    rows = (page==='recent'?d.recent.map(d.product):d.products)
      .filter(p=>productMatches(p)&&(!choice||Boolean(p.available)===Boolean(+choice)))
  }
  const part=rows.slice(index,index+10)
  return (orders?orderTable(d,part,page==='queue',page==='queue'):productTable(part,page==='recent'))+
    (rows.length?`<div class="pager">${index+1}–${index+part.length} / ${num(rows.length)}
     <button data-action="prev" aria-label="Trang trước" ${index?'':'disabled'}>${icon('ChevronLeft')}</button>
     <button data-action="more" aria-label="Trang sau" ${index+10>=rows.length?'disabled':''}>${icon('ChevronRight')}</button></div>`:'')
}

export const levels = n => priorities.slice(1).map((v,i)=>`<option value="${i+1}" ${i+1===n?'selected':''}>${v}</option>`).join('')

export function orderActions(o) {
  if(o.state>1) return ''
  return action('cancel','Hủy đơn','','danger',o.id)+(o.state?
    action('priority','Đổi ưu tiên','Settings2','',o.id)+action('ship','Xuất kho','ArrowUpFromLine','primary',o.id):
    action('retry','Kiểm tra lại','RefreshCw','primary',o.id))
}
function orderDetail(d,o) {
  const rows=o.lines.map(l=>{
    const p=d.product(l.id)
    return `<tr><td><div class="item">${productIcon(p)}<div>${esc(p.name)}<br>${idLink('products',p.id)}</div></div></td>
    <td class="numeric">${num(l.qty)}</td><td class="numeric">${num(p.available)}</td>
    ${o.state===0?`<td class="end">${p.available<l.qty?intake(p.id,'small'):'Đủ hàng'}</td>`:''}</tr>`
  }).join('')
  const notes=['Đơn chưa giữ hàng. Nhập đủ các mặt hàng rồi chọn Kiểm tra lại.',
    'Kho đã giữ đủ hàng cho đơn này. Xuất kho sẽ trừ số lượng tồn và số lượng đã giữ.',
    'Hàng đã xuất kho. Đơn đã hoàn thành.', 'Đơn đã hủy và không còn giữ hàng.']
  return `${heading(`<a href="#orders" aria-label="Danh sách đơn">${icon('ArrowLeft',21)}</a><span class="mono">${esc(o.id)}</span> ${tag(o)}`,orderActions(o))}
    <div class="columns"><div><article><h2>Sản phẩm trong đơn ${count(o.lines.length)}</h2>
      ${table(['Sản phẩm','>Số lượng','>Khả dụng',...(o.state===0?['']:[])],rows,'order-detail')}
      <div class="section"><b>Tổng số lượng</b><b class="mono">${num(qty(o))}</b></div></article>
      <article><h2>Trạng thái xử lý</h2><p>${notes[o.state]}</p>
      ${o.state===1?`<a href="#queue">Vị trí trong hàng đợi &nbsp; ${d.queue.indexOf(o.id)+1} / ${d.queue.length} ${icon('ArrowRight')}</a>`:''}</article></div>
      <article><h2>Thông tin đơn</h2><dl><dt>Mức ưu tiên</dt><dd>${priority(o)}</dd>
      <dt>Thời gian đặt</dt><dd>${time(o.placed)}</dd><dt>Hạn giao</dt><dd>${time(o.deadline)}</dd></dl></article></div>`
}

function productDetail(d,p) {
  const orders=d.orders.filter(o=>o.lines.some(l=>l.id===p.id))
  return heading(`<a href="#products" aria-label="Danh sách sản phẩm">${icon('ArrowLeft',21)}</a>${esc(p.name)}`,intake(p.id,'primary'))+
    `<article><h2>${esc(p.id)}</h2><dl>${[['Tồn kho',p.stock],['Đã giữ',p.reserved],['Khả dụng',p.available]].map(([k,v])=>`<dt>${k}</dt><dd class="mono">${num(v)}</dd>`).join('')}
    <dt>Biến động gần nhất</dt><dd>${time(p.changed)}</dd></dl></article>
    <div class="section"><h2>Đơn hàng liên quan ${count(orders.length)}</h2></div>`+orderTable(d,orders)
}

function dataPage(d) {
  return heading('Dữ liệu CSV',action('reset','Khôi phục dữ liệu mẫu','RotateCcw'))+

    table(['Tệp','Nội dung','>Số bản ghi',''],[
      ['products','Sản phẩm',d.products.length],['orders','Đơn hàng',d.orders.length],
      ['order_items','Chi tiết đơn hàng',d.orders.reduce((n,o)=>n+o.lines.length,0)],
      ['recent','Biến động gần đây',d.recent.length]
    ].map(([file,label,n])=>`<tr><td><div class="item">${icon('FileSpreadsheet')} <code>${file}.csv</code></div><div class="compact muted">${label}</div></td><td>${label}</td>
        <td class="numeric">${num(n)}</td><td class="end"><a download href="/csv/${file}.csv">${icon('Download')} Tải xuống</a></td></tr>`).join(''),'files')
}

function benchmark(bench,size,source) {
  if(!bench) return empty('Không đọc được số liệu benchmark.')
  const set=bench[source], data=set.filter(row=>row.n===size)
  if(data.length!==11 || data.some(r=>!(Number(r.ns_trung_vi)>0))) return empty('Bộ số liệu chưa đầy đủ.')
  const sizes=[...new Set(set.map(row=>row.n))]
  const names=['MC1 · Tra sản phẩm','MC1 · Tra đơn hàng','MC2 · Xem đơn tiếp theo','MC2 · Lấy đơn tiếp theo ra','R2 · Hủy đơn theo mã']
  const tests=names.map((label,i)=>({label,fast:+data[i*2].ns_trung_vi,slow:+data[i*2+1].ns_trung_vi,
    method:['Bảng băm','Bảng băm','Heap','Heap','Bảng băm và heap'][i]}))
  const ns=x=>x>=1000000?num(x/1000000)+' ms':x>=1000?num(x/1000)+' µs':num(x)+' ns'
  return heading('Benchmark',`<a class="btn" download href="/csv/ket_qua${source==='base'?'':source}.csv">${icon('Download')} Tải CSV</a>`)+
    `<div class="filter"><select id="source" aria-label="Bộ số liệu"><option value="base">17/12/2026 · Hai mốc</option>
      <option value="_ba_moc" ${source==='base'?'':'selected'}>20/12/2026 · Ba mốc</option></select>
      <select id="size" aria-label="Quy mô">${sizes.map(n=>`<option value="${n}" ${n===size?'selected':''}>${num(n)} bản ghi</option>`).join('')}</select></div>
    <div class="benchStats">${[['Nạp dữ liệu',ns(+data[10].ns_trung_vi)],['Tra đơn hàng',ns(tests[1].fast)],['Xem đơn tiếp theo',ns(tests[2].fast)]].map(([k,v])=>`<article>${k}<strong>${v}</strong></article>`).join('')}</div>
    <article><h2>Thời gian trung vị mỗi thao tác</h2><p>Thanh ngắn hơn biểu thị thời gian thấp hơn. Mỗi cặp dùng thời gian quét tuyến tính làm mốc 100%.</p>
    ${tests.map(t=>`<div class="measure"><div class="section"><b>${t.label}</b><span class="code">Nhanh gấp ${num(t.slow/t.fast)} lần</span></div>
      ${[[t.method,t.fast],['Quét tuyến tính',t.slow]].map(([label,value])=>`<div class="bar"><span>${label}</span><div><i style="width:${100*value/t.slow}%"></i></div><code>${ns(value)}</code></div>`).join('')}</div>`).join('')}
    </article>`
}

export function view(d,page,id,state,bench,size,source) {
  if(page==='home') return home(d)
  if(page==='data') return dataPage(d)
  if(page==='bench') return benchmark(bench,size,source)
  if(!id) return listPage(d,page,state)
  if(page==='orders' && d.order(id)) return orderDetail(d,d.order(id))
  if(page==='products' && d.product(id)) return productDetail(d,d.product(id))
  return empty('Không tìm thấy mã này.')
}
