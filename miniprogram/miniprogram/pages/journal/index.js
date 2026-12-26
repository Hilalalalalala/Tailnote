const model=require('../../utils/model')
Page({
  data:{items:[],failed:false},
  onShow(){this.refresh()},
  refresh(){
    try{this.setData({items:model.records().filter(entry=>entry.note)
      .sort((a,b)=>(b.noteTime||b.time)-(a.noteTime||a.time)),failed:false})}
    catch(e){this.setData({failed:true});model.error()}
  },
  open:model.open,
  library(){wx.navigateTo({url:'/pages/library/index'})},
  settings(){
    wx.showActionSheet({itemList:['关于尾调与隐私','清空全部手记和收藏'],success:res=>{
      if(res.tapIndex===0) wx.showModal({title:'关于尾调',content:'供成年人查阅酒类与无酒精饮品风味，配方仅作参考。不提供购买或交易。未成年人请勿饮酒，酒后勿驾车。\n\n手记与收藏仅保存在本机，不会上传或跨设备同步。换机或清理微信存储可能丢失数据。可在风味页删除单条，在本菜单清空全部。\n\n无需登录，不调用麦克风或定位。窗外城市为手选场景。',showCancel:false})
      else if(res.tapIndex===1) this.clearAll()
    }})
  },
  clearAll(){
    wx.showModal({title:'清空手记和收藏？',content:'本机所有饮品手记和酒柜收藏都将删除，无法恢复。',confirmText:'全部清空',confirmColor:'#ba3d2a',
      success:res=>{
        if(!res.confirm)return
        try{model.clear();this.refresh();wx.showToast({title:'已清空',icon:'none'})}
        catch(e){model.error()}
      }
    })
  }
})
