const catalog = require('./catalog')
const key = 'tailnote.journal.v1'
const categories = ['全部','无酒精','鸡尾酒'].concat(
  [...new Set(catalog.filter(item => !item.mix).map(item => item.category))])
function norm(text) {
  const normalized = typeof text.normalize === 'function' ? text.normalize('NFD') : text
  return normalized.toLowerCase().replace(/[\u0300-\u036f]/g, '')
    .replace(/[^a-z0-9\u3400-\u9fff]/g, '').replace(/whisky/g,'whiskey')
    .replace(/红酒/g,'红葡萄酒').replace(/格兰芬迪/g,'格兰菲迪').replace(/莫希托/g,'莫吉托')
}
const index = catalog.map(item => norm([item.name,item.en,item.category,item.info,item.detail,item.flavor].join(' ')))
function find(category, query) {
  const terms = query.trim().split(/\s+/).map(norm).filter(Boolean)
  return catalog.filter(item => (category === '全部' || category === item.category) &&
    terms.every(term => index[item.id].includes(term)))
}
function load() {
  const data = wx.getStorageSync(key)
  if (data === '' || data === undefined) return {}
  if (!data || typeof data !== 'object' || Array.isArray(data) ||
    Object.keys(data).some(id => !catalog[id] || !data[id] ||
      typeof data[id].note !== 'string' || typeof data[id].favorite !== 'boolean' ||
      !Number.isFinite(data[id].time))) {
    throw Error('本地数据格式异常')
  }
  return data
}
function update(id, patch) {
  const data = load()
  const record = Object.assign({ note:'', favorite:false },data[id],patch,{time:Date.now()})
  if (patch.note) record.noteTime = record.time
  if (record.favorite || record.note) data[id] = record
  else delete data[id]
  wx.setStorageSync(key,data)
  return record
}
function records() {
  const data = load()
  return Object.keys(data).map(id => {
    const {name,category} = catalog[id]
    const entry = data[id]
    const date = new Date(entry.noteTime || entry.time)
    return {id,name,category,...entry,date:[date.getFullYear(),date.getMonth()+1,date.getDate()].join('.')}
  }).sort((a,b) => b.time-a.time)
}
function error() {
  wx.showModal({ title:'无法访问本机手记', content:'操作未完成。请检查微信存储空间后重试，已有数据请勿直接清除。', showCancel:false })
}
function open(event) {
  wx.navigateTo({url:'/pages/detail/index?id=' + event.currentTarget.dataset.id})
}
module.exports = {catalog,categories,find,load,update,records,error,open,clear:()=>wx.removeStorageSync(key)}
