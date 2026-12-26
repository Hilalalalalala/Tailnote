const model = require('../../utils/model')
const towns = [['东京','room'],['上海','city1'],['香港','city2'],['巴黎','city4'],['京都','city5'],['深圳','city7']]
const hosts = [
  {name:'阿墨',special:'威士忌 · 干邑',ids:[0,7,37,79,15,81],lines:['窗边的位置还空着。\n才不是特意给你留的。','海盐，泥煤……像有人在海边烧木头。','领结？我自己会系。大概。','雨没停。再坐一会儿吧。']},
  {name:'麦芽',special:'啤酒 · 嗨棒',ids:[143,104,265,255,260,252],lines:['你终于来啦！听见了吗？\n冰块叮当响，像我跑过来的脚步！','等等！这个味道我好像在哪里刨到过！','今天的风闻起来有点像麦芽。嘿，像我！','握个爪？左边还是右边？']},
  {name:'沈砚',special:'经典鸡尾酒 · 威士忌',ids:[11,9,26,109,8,19],lines:['外面很吵吧。\n坐一会儿，想说什么我都听着。','给香气一点时间。海风会慢慢出来。','今晚的唱片，还是你喜欢的那一面。','不想说话也没关系。听雨吧。']},
  {name:'铃兰',special:'香槟 · 花果鸡尾酒',ids:[119,6,187,165,76,410],lines:['今天的花是紫罗兰。\n你看，杯子里也是这个颜色。','气泡浮起来的声音，很像小小的掌声。','有一点酸？我就知道你会皱鼻子。','给你留了一枝花，藏在菜单后面了。']},
  {name:'零号',special:'创意鸡尾酒',ids:[160,137,117,178,425,141],lines:['夜班程序启动。\n正在计算人类所说的「微妙」。','检测到烟熏气息。已排除吧台起火。','幽默模块加载完成。请自行选择笑点。','天气持续降雨。建议为我配备雨伞。']}
]
const featured=[0,37,18,7,79,4,6,100,104,252,9,10,119,178,12,160,165,151,13,425]
const collection=featured.concat(model.catalog.map(x=>x.id).filter(id=>!featured.includes(id)))
const chapters=model.categories.slice(1).map(name=>{
  const items=model.catalog.filter(item=>item.category===name)
  return {name,id:items[0].id,count:items.length}
})
Page({
  data:{top:40,height:32,slide:1,city:'东京',scene:'room',hosts,shift:0,host:hosts[0],line:hosts[0].lines[0],x:0,y:0,
    pick:model.catalog[0],chooser:false,audition:0,shelves:[],bookmarks:false,number:1,total:1,chapters,stars:0},
  onLoad(){
    const capsule=wx.getMenuButtonBoundingClientRect()
    if(capsule && capsule.height>0)this.setData({top:capsule.top,height:capsule.height})
    let index=0
    try{index=Number(wx.getStorageSync('tailnote.host'))}catch(e){}
    this.selectHost(hosts[index]?index:0)
  },
  onShow(){this.refresh()},
  onHide(){clearTimeout(this.timer);this.setData({x:0,y:0})},
  onUnload(){clearTimeout(this.timer)},
  selectHost(index){
    clearTimeout(this.timer)
    const host=hosts[index]
    this.turn=0;this.drink=0
    this.setData({host,shift:index,audition:index,line:host.lines[0],pick:model.catalog[host.ids[0]],x:0,y:0,chooser:false})
  },
  changeHost(){
    const index=this.data.audition
    this.selectHost(index)
    try{wx.setStorageSync('tailnote.host',index)}catch(e){wx.showToast({title:'本次换班仅临时生效',icon:'none'})}
  },
  choose(){this.setData({audition:this.data.shift,chooser:true})},
  close(){this.setData({chooser:false})},
  previousHost(){this.setData({audition:(this.data.audition+4)%5})},
  nextHost(){this.setData({audition:(this.data.audition+1)%5})},
  hostSwipe(e){this.setData({audition:e.detail.current})},
  pet(){
    clearTimeout(this.timer)
    const host=this.data.host
    this.turn=this.turn%(host.lines.length-1)+1
    const pose=[0,1,2,6][this.turn]
    this.setData({line:host.lines[this.turn],x:-(pose%3)*100,y:-Math.floor(pose/3)*100})
    this.timer=setTimeout(()=>this.setData({line:host.lines[0],x:0,y:0}),4500)
  },
  another(){
    clearTimeout(this.timer)
    const host=this.data.host
    this.drink=(this.drink+1)%host.ids.length
    const pick=model.catalog[host.ids[this.drink]]
    this.setData({pick,line:pick.name+'\n'+pick.flavor,x:0,y:0})
  },
  city(){
    wx.showActionSheet({itemList:towns.map(t=>t[0]),success:res=>{
      const [city,scene]=towns[res.tapIndex]
      this.setData({city,scene})
    }})
  },
  swipe(e){this.setData({slide:e.detail.current})},
  bar(){this.setData({slide:1})},
  wall(){this.setData({slide:0})},
  menu(){this.setData({slide:2})},
  refresh(){
    try{this.saved=model.records().filter(r=>r.favorite).map(r=>Number(r.id))}
    catch(e){this.saved=[];model.error()}
    this.setData({stars:this.saved.length})
    this.fill(this.data.number)
  },
  fill(n){
    const ids=this.data.bookmarks?this.saved:collection
    const total=Math.max(1,Math.ceil(ids.length/20))
    const number=Math.max(1,Math.min(n,total))
    const shelves=[]
    for(let i=0;i<5;i++){
      const offset=(number-1)*20+i*4
      shelves.push({row:i,ids:ids.slice(offset,offset+4)})
    }
    this.setData({shelves,number,total})
  },
  toggle(){this.setData({bookmarks:!this.data.bookmarks});this.fill(1)},
  prev(){this.fill(this.data.number===1?this.data.total:this.data.number-1)},
  next(){this.fill(this.data.number===this.data.total?1:this.data.number+1)},
  touch(e){this.start=e.touches[0]},
  release(e){
    if(!this.start)return
    const end=e.changedTouches[0],dy=end.clientY-this.start.clientY,dx=end.clientX-this.start.clientX
    this.start=null
    if(dx>60&&dx>Math.abs(dy)*1.4)this.next()
    else if(Math.abs(dy)>55&&Math.abs(dy)>Math.abs(dx)*1.4)dy<0?this.next():this.prev()
  },
  journal(){wx.navigateTo({url:'/pages/journal/index'})},
  library(e){wx.navigateTo({url:'/pages/library/index?category='+encodeURIComponent(e.currentTarget.dataset.name||'全部')})},
  open:model.open
})
