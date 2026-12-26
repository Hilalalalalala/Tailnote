const model = require('../../utils/model')
const batch=24
Page({
  data:{query:'',categories:model.categories,category:'全部',items:[],count:0,stars:{},offset:0},
  onLoad(options){
    const category=decodeURIComponent(options.category || '全部')
    if(model.categories.includes(category))this.setData({category})
    this.search()
  },
  onShow(){this.sync()},
  sync(){
    try{
      const stars={}
      for(const row of model.records()) if(row.favorite) stars[row.id]=true
      this.setData({stars})
    }catch(e){model.error()}
  },
  favorite(event){
    const id=Number(event.currentTarget.dataset.id)
    try{model.update(id,{favorite:!this.data.stars[id]});this.sync()}
    catch(e){model.error()}
  },
  type(event){this.setData({query:event.detail.value});this.search()},
  choose(event){this.setData({category:event.currentTarget.dataset.name});this.search()},
  reset(){this.setData({query:'',category:'全部',offset:0});this.search()},
  search(){
    this.matches=model.find(this.data.category,this.data.query)
    this.setData({items:this.matches.slice(0,batch),count:this.matches.length})
    wx.pageScrollTo({scrollTop:0,duration:0})
  },
  scroll(event){this.lastScroll=event.detail.scrollLeft},
  clear(){
    this.setData({offset:this.lastScroll||0},()=>this.reset())
  },
  more(){
    if(this.data.items.length<this.matches.length){
      const patch={}
      this.matches.slice(this.data.items.length,this.data.items.length+batch)
        .forEach((item,i)=>{patch['items['+(this.data.items.length+i)+']']=item})
      this.setData(patch)
    }
  },
  onReachBottom(){this.more()},
  open:model.open
})
