import {pages, view, sidebar, toolbar, listing, icon, tool, action, href, esc, levels,
        priority, orderActions, num, time, tag} from './views.js'

const $ = selector => document.querySelector(selector)
const dialog = $('dialog')
let d, bench, page, id, state, index, noticeTimer
let size='100000', source='base', busy=false

async function api(...fields) {
  const response = await fetch('/api',{method:'POST',headers:{'Content-Type':'application/json'},
    body:JSON.stringify(fields)})
  const result = await response.json()
  if(result.error || !response.ok) throw Error(result.error || 'Không kết nối được máy chủ.')
  return result
}

function snapshot(result) {
  const products=new Map(result.products.map(p=>[p.id,p]))
  const orders=new Map(result.orders.map(o=>[o.id,o]))
  d={...result,order:key=>orders.get(key),product:key=>products.get(key)}
}

function show(message,error=false) {
  clearTimeout(noticeTimer)
  const el=$('#notice')
  el.hidden=false
  el.className=error?'error':''
  el.innerHTML=icon(error?'CircleAlert':'CircleCheck')+esc(message)
  noticeTimer=setTimeout(()=>el.hidden=true,3800)
}

function updateList() {
  $('#results').innerHTML=listing(d,page,state,$('#filter').value.trim(),$('.filter select').value,index)
}

function render() {
  if(!d) return
  const [path,params]=location.hash.slice(1).split('?')
  const [key,encoded]=path.split('/')
  page=Object.hasOwn(pages,key)?key:'home'
  try {id=decodeURIComponent(encoded||'')} catch {id=''}
  const status=new URLSearchParams(params).get('state')
  state=page==='orders' && /^[0-3]$/.test(status)?Number(status):-1
  document.title=(id||pages[page][0])+' · Quản lý kho UTE'
  $('#sidebar').innerHTML=sidebar(d,page)
  $('#toolbar').innerHTML=toolbar(page,id)
  $('#page').innerHTML=view(d,page,id,state,bench,size,source)
  if($('#filter')) {
    index=0
    updateList()
    $('#filter').oninput=$('.filter select').onchange=()=>{index=0;updateList()}
  }
  if($('#size')) {
    $('#size').onchange=e=>{size=e.target.value;render()}
    $('#source').onchange=e=>{source=e.target.value;size='100000';render()}
  }
}

async function refresh(announce=false) {
  if(busy) return
  busy=true
  try {
    snapshot(await api('state'))
    bench=await fetch('/api/bench').then(r=>r.ok?r.json():null).catch(()=>null)
    render()
    if(announce) show('Đã cập nhật dữ liệu kho.')
  } catch(e) {
    $('#page').innerHTML=`<h2>Không kết nối được với kho</h2><p>${esc(e.message)}</p>${action('refresh','Thử lại','RefreshCw')}`
  } finally {busy=false}
}

function modal(title,body,submit='',danger=false) {
  dialog.innerHTML=`<form><div class="dialogHead"><h2 id="dialog-title">${title}</h2>${tool('close','Đóng','X')}</div>
    <div class="fields">${body}<div id="error" role="alert"></div></div>
    ${submit?`<footer>${action('close','Quay lại')}<button class="btn ${danger?'destructive':'primary'}" type="submit">${submit}</button></footer>`:''}</form>`
  if(!dialog.open) dialog.showModal()
  dialog.querySelector('input,select')?.focus()
  return $('dialog form')
}

function search() {
  const form=modal('Tìm kiếm',`<label class="query">${icon('Search')}<input type="search" placeholder="Mã đơn, mã hoặc tên sản phẩm…" aria-label="Tìm kiếm" required></label><div id="matches"></div>`)
  const field=form.querySelector('input')
  function display(exact) {
    const q=field.value.trim().toLocaleLowerCase('vi')
    const has=s=>s.toLocaleLowerCase('vi').includes(q)
    const matches=exact?[
      ...(exact.order?[d.order(field.value.trim())]:[]),...(exact.product?[d.product(field.value.trim())]:[])
    ].filter(Boolean):[
      ...d.orders.filter(o=>has(o.id)).slice(0,5),...d.products.filter(p=>has(p.id)||has(p.name)).slice(0,5)]
    $('#matches').innerHTML=matches.map(x=>`<a href="${href(x.lines?'orders':'products',x.id)}">
      ${icon(x.lines?'ShoppingBag':'Package')} <span class="code">${esc(x.id)}</span>
      ${x.lines?tag(x):esc(x.name)}${icon('ChevronRight')}</a>`).join('')||'<p>Không có kết quả phù hợp.</p>'
  }
  field.oninput=()=>display()
  display()
  form.onsubmit=async e=>{
    e.preventDefault()
    try {
      const key=field.value.trim()
      const hit=await api('lookup',key)
      if(field.value.trim()!==key||!dialog.contains(form))return
      if(hit.product||hit.order)display(hit)
      if($('#matches').childElementCount===1||(!hit.product&&!hit.order)) $('#matches a')?.click()
    }catch(err){$('#error').textContent=err.message}
  }
}

function date(plus=0) {
  const now=new Date()
  now.setDate(now.getDate()+plus)
  return new Date(now-now.getTimezoneOffset()*60000).toISOString().slice(0,16)
}
const input=(name,label,type='text',value='',extra='')=>
  `<label>${label}<input required name="${name}" type="${type}" value="${esc(value)}" ${extra}></label>`
const dateField=(name,label,plus=0)=>input(name,label,'datetime-local',date(plus),'min="1000-01-01T00:00" max="9999-12-31T23:59"')
const amount=()=>input('qty','Số lượng','number',1,'min="1" max="1000000000"')
const urgency=n=>`<label>Mức ưu tiên<select name="urgency">${levels(n)}</select></label>`
const productSelect=key=>`<label>Sản phẩm<select required name="product"><option value="">Chọn sản phẩm</option>${d.products.map(p=>
  `<option value="${esc(p.id)}" ${p.id===key?'selected':''}>${esc(p.id)} · ${esc(p.name)} (${num(p.available)} khả dụng)</option>`).join('')}</select></label>`
const line=()=>`<div class="line">${productSelect('')}${amount()}${tool('removeLine','Bỏ dòng','Trash2')}</div>`
function edit(op,key) {
  const o=d.order(key)
  const product=d.product(key)
  if((op==='restock'||op==='place')&&!d.products.length) return show('Hãy thêm sản phẩm trước.',true)
  let title,body,submit,success
  switch(op) {
    case 'add':
      title='Thêm sản phẩm'
      body=input('id','Mã sản phẩm')+input('name','Tên sản phẩm')
      success='Đã thêm sản phẩm.'
      break
    case 'restock':
      title='Nhập kho'
      body=productSelect(product?.id)+amount()+dateField('now','Thời gian nhập')
      success='Đã nhập kho.'
      break
    case 'place':
      title='Tạo đơn hàng'
      body=`<div class="pair">${input('id','Mã đơn hàng')}${urgency(1)}</div>
        <div class="pair">${dateField('placed','Thời gian đặt')}${dateField('deadline','Hạn giao',1)}</div>
        <div id="lines">${line()}</div>${action('addLine','Thêm dòng','Plus','small')}
        <p>Nếu thiếu một mặt hàng, cả đơn sẽ chờ hàng và chưa giữ tồn kho.</p>`
      success='Đã tạo đơn hàng.'
      break
    case 'priority':
      title='Đổi mức ưu tiên'
      body=`<p>Đơn ${esc(key)} · Mức hiện tại ${priority(o)}</p>`+urgency(o.urgency)
      success='Đã cập nhật thứ tự hàng đợi.'
      submit='Lưu thay đổi'
      break
    case 'limit':
      title='Giới hạn biến động kho'
      body=input('limit','Số sản phẩm gần nhất (K)','number',d.limit,'min="1" max="1000000"')+
        '<p>Khi giảm K, các mục cũ vượt giới hạn sẽ bị loại khỏi danh sách.</p>'
      success='Đã đổi giới hạn K.'
      submit='Lưu thay đổi'
      break
    case 'cancel':
    case 'ship':
    case 'retry': {
      const labels={
        ship:['Xuất kho','Số lượng tồn kho và số lượng đã giữ sẽ giảm tương ứng.','Đã xuất kho.'],
        retry:['Kiểm tra lại','Nếu đủ hàng, hệ thống sẽ giữ hàng và thêm đơn vào hàng đợi.','Đơn đã vào hàng đợi.'],
        cancel:['Hủy đơn','Đơn không thể khôi phục sau khi hủy. Hàng đã giữ sẽ được trả lại.','Đã hủy đơn.']}
      const [verb,note,msg]=labels[op]
      title=verb+' · '+esc(o.id)
      body=o.lines.map(l=>`<div class="section">${esc(d.product(l.id).name)}<code>× ${num(l.qty)}</code></div>`).join('')+
        (op==='ship'?dateField('now','Thời gian xuất'):'')+`<p>${note}</p>`
      success=msg
      submit=verb
      break
    }
    case 'reset':
      title='Khôi phục dữ liệu mẫu?'
      body='<p>Thao tác này ghi đè toàn bộ dữ liệu của kho web bằng bộ mẫu 5 sản phẩm và 8 đơn. Hãy tải CSV trước nếu muốn giữ bản hiện tại.</p>'
      submit='Khôi phục'
      success='Đã khôi phục dữ liệu mẫu.'
      break
    default: return
  }
  const form=modal(title,body,submit||title,['cancel','reset'].includes(op))
  form.onsubmit=async e=>{
    e.preventDefault()
    if(busy)return
    const fd=new FormData(form)
    const val=name=>fd.get(name)?.trim()
    const stamp=name=>val(name)?.replace(/\D/g,'')
    const args={
      add:[val('id'),val('name')],restock:[val('product'),val('qty'),stamp('now')],
      priority:[key,val('urgency')],limit:[val('limit')],ship:[key,stamp('now')],cancel:[key],retry:[key],reset:[],
      place:[val('id'),stamp('placed'),stamp('deadline'),val('urgency'),
        ...fd.getAll('product').flatMap((p,i)=>[p,fd.getAll('qty')[i]])]
    }[op]
    const confirm=form.querySelector('[type=submit]')
    busy=confirm.disabled=true
    try {
      if(op==='place' && stamp('placed')>stamp('deadline')) throw Error('Hạn giao phải từ thời gian đặt trở đi.')
      if(args.some(a=>!a)) throw Error('Vui lòng điền đủ thông tin.')
      snapshot(await api(op,...args))
      dialog.close()
      if(op==='add'||op==='place') location.hash=href(op==='add'?'products':'orders',val('id'))
      render()
      show(success)
    } catch(err){$('#error').textContent=err.message}
    finally {busy=confirm.disabled=false}
  }
}

function activate(op,key) {
  switch(op) {
    case 'refresh': return refresh(true)
    case 'menu': return document.body.classList.toggle(matchMedia('(max-width: 900px)').matches?'open':'collapsed')
    case 'search': return search()
    case 'close': return dialog.close()
    case 'help': return modal('Hướng dẫn nhanh',`<h3>Tra cứu</h3><p>Nhấn Ctrl + K để tìm sản phẩm hoặc đơn hàng. Nhập mã chính xác rồi nhấn Enter để tra qua bảng băm.</p>
      <h3>Xử lý đơn</h3><p>Vào Hàng đợi xử lý để xem đơn tiếp theo. Chọn mã đơn để đổi ưu tiên, xuất kho hoặc hủy đơn. Với đơn chờ hàng, nhập đủ hàng rồi chọn Kiểm tra lại.</p>
      <h3>Dữ liệu</h3><p>Kho web tự lưu sau mỗi thay đổi. Vào Dữ liệu CSV để tải xuống hoặc khôi phục dữ liệu mẫu.</p>`)
    case 'next':
      if(!d.next) return show('Không có đơn cần xử lý.')
      key=d.next
      // Dùng cùng hộp thông tin với từng dòng trong hàng đợi.
    case 'orderMenu': {
      const o=d.order(key)
      return modal((op==='next'?'Đơn tiếp theo · ':'Đơn hàng · ')+esc(o.id),
        `<div class="actions">${tag(o)} ${priority(o)}</div>
        <dl><dt>Thời gian đặt</dt><dd>${time(o.placed)}</dd>
          <dt>Hạn giao</dt><dd>${time(o.deadline)}</dd></dl>
        ${o.lines.map(l=>`<div class="section">${esc(d.product(l.id).name)}<code>× ${num(l.qty)}</code></div>`).join('')}
        <a href="${href('orders',key)}">Xem chi tiết đơn ${icon('ArrowRight')}</a>
        <div class="actions">${orderActions(o)}</div>`)
    }
    case 'addLine': return $('#lines').insertAdjacentHTML('beforeend',line())
    case 'more': case 'prev':
      index+=op==='more'?10:-10
      updateList()
      return
    default: edit(op,key)
  }
}

document.addEventListener('click',e=>{
  if(e.target===dialog) {
    if(busy)return
    const r=dialog.getBoundingClientRect()
    if(e.clientX<r.left||e.clientX>r.right||e.clientY<r.top||e.clientY>r.bottom) dialog.close()
    return
  }
  const button=e.target.closest('[data-action]')
  if(button) {
    const op=button.dataset.action
    if(op==='removeLine')return button.closest('.line').remove()
    if(op!=='menu') document.body.classList.remove('open')
    if(!busy||op==='menu')activate(op,button.dataset.id)
    return
  }
  if(e.target.closest('a')){
    document.body.classList.remove('open')
    dialog.close()
    return
  }
  const row=e.target.closest('[data-url]')
  if(row && !getSelection().toString()) location.hash=row.dataset.url
})
dialog.addEventListener('cancel',e=>{if(busy)e.preventDefault()})
document.addEventListener('keydown',e=>{
  if(e.key==='Escape') document.body.classList.remove('open')
  if((e.ctrlKey||e.metaKey)&&e.key.toLowerCase()==='k'){
    e.preventDefault()
    if(d&&!dialog.open&&!busy)search()
  }
})
window.addEventListener('hashchange',()=>{dialog.close();render();window.scrollTo(0,0)})
refresh()

