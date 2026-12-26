const model = require('../../utils/model')
Page({
  data:{item:null,favorite:false,note:'',saved:'',blocked:false,editing:false},
  onLoad(options) {
    const id = Number(options.id)
    const item = model.catalog[id]
    if (!item) return
    const tones=['#73502e','#54344a','#345653','#50416c','#6e3628']
    this.setData({item,tone:tones[id%tones.length]})
    try {
      const entry = model.load()[id]
      if (entry) this.setData({favorite:entry.favorite,note:entry.note,saved:entry.note})
    } catch (e) {
      this.setData({blocked:true})
      model.error()
    }
  },
  edit(){this.setData({editing:true})},
  cancel(){
    this.setData({editing:false,note:this.data.saved})
    if(wx.disableAlertBeforeUnload) wx.disableAlertBeforeUnload()
  },
  type(event) {
    this.setData({note:event.detail.value})
    if (wx.enableAlertBeforeUnload && wx.disableAlertBeforeUnload) {
      if (this.data.note !== this.data.saved) wx.enableAlertBeforeUnload({message:'手记尚未保存，确定离开吗？'})
      else wx.disableAlertBeforeUnload()
    }
  },
  favorite() {
    try {
      const item = model.update(this.data.item.id,{favorite:!this.data.favorite})
      this.setData({favorite:item.favorite})
      wx.showToast({title:item.favorite?'已加入酒柜':'已取消收藏',icon:'none'})
    } catch (e) { model.error() }
  },
  save() {
    const note = this.data.note.trim()
    if (!note) return wx.showToast({title:'请先写下风味',icon:'none'})
    this.write(note)
  },
  remove() {
    wx.showModal({
      title:'删除这条手记？',content:'收藏状态会保留，删除的文字无法恢复。',confirmText:'删除',
      success:res=>{ if (res.confirm) this.write('') }
    })
  },
  write(note) {
    try {
      model.update(this.data.item.id,{note})
      this.setData({note,saved:note,editing:false})
      if (wx.disableAlertBeforeUnload) wx.disableAlertBeforeUnload()
      wx.showToast({title:note?'已保存到本机':'手记已删除',icon:'none'})
    } catch (e) { model.error() }
  },
  home(){ wx.reLaunch({url:'/pages/home/index'}) }
})
