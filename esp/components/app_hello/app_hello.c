// Tailnote, 480x480. Shared by the board, GSP host and the headless interaction test.
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "db.h"
#include "pictures.h"
#include "letters.h"
#ifndef TEST_UI
#include "app_hello.h"
#include "bundle_gsp.h"
#endif
#ifdef ESP_PLATFORM
#include "esp_heap_caps.h"
#include "nvs.h"
extern const unsigned char images[] asm("_binary_pictures_bin_start");
#else
static unsigned char *images;
#endif
enum Page {HOME,INDEX,LIST,CARD,SHELF,CITIES,GAME,TALK,QUIZ,SCORE,PAIR,SEARCH,DETAIL,CHOOSE,GUIDE,ALBUM,NOTES};
#define LIMIT 1024
#define W 480
#define BG 0x1d1620
#define GOLD 0xffda98
#define WARM 0xf9b153
#define PAPER 0xffefce
#define INK 0x412020
#define RUST 0xa15532
#define ROSE 0xf57c85
typedef struct {uint32_t tag;uint16_t ids[LIMIT],tastes[NUM],total,city,last,step,wins,story,heart;unsigned char won[56];} Saved;
static Saved save;
static struct {
 int page,cat,rows[NUM],n,index,first,cur,origin,top,detail;
 int pose,t,until,phase,started,tasting,level,undo,glasses;
 int q,options[3],right,pick,story,answer,match[12],a,b,matched,moves,freeze;
 int sx,sy,x,y,down,album,seed;
 char line[260],query[14];
} a;
static uint16_t *fb;
static int rng(int n){a.seed=(int)(((unsigned)a.seed*1664525u+1013904223u)&0x7fffffff);return (a.seed>>5)%n;}
static int min2(int x,int y){return x<y?x:y;}
static int max2(int x,int y){return x>y?x:y;}
static uint16_t rgb(unsigned c){return ((c>>8)&0xf800)|((c>>5)&0x7e0)|((c>>3)&31);}
static void rect(int x,int y,int w,int h,unsigned color){
 uint16_t k=rgb(color);
 int end=min2(x+w,W),start=max2(x,0);
 for(int j=max2(y,0);j<min2(y+h,W);j++)for(int i=start;i<end;i++)fb[j*W+i]=k;
}
static void picture(int id,int cx,int foot,int height){
 const struct Pic *p=&art[id];
 const unsigned char *src=images+p->pos+512;
 const uint16_t *palette=(const uint16_t *)(images+p->pos);
 int width=height*p->w/p->h,left=cx-width/2,top=foot-height;
 for(int j=max2(-top,0);j<min2(height,W-top);j++){
  const unsigned char *row=src+(j*p->h/height)*p->w;
  for(int k=max2(-left,0);k<min2(width,W-left);k++){
   int q=row[k*p->w/width];if(q)fb[(j+top)*W+left+k]=palette[q];
  }
 }
}
static int cpnext(const char **s){
 const unsigned char *p=(const unsigned char*)*s;
 int c=*p++,n=c<128?0:c<224?1:c<240?2:3;
 if(n)c&=(1<<(6-n))-1;
 while(n--&&*p)c=c*64+(*p++&63);
 *s=(const char*)p;return c;
}
static int advance(int c,int sz){return c<128?(sz*57+50)/100:sz;}
static int span(const char *s,int sz){int w=0;while(*s)w+=advance(cpnext(&s),sz);return w;}
static void glyph(int c,int x,int y,int size,uint16_t ink){
 int l=0,r=(int)(sizeof letters/sizeof letters[0])-1;
 while(l<=r){
  int m=(l+r)/2;
  if(c<letters[m].cp)r=m-1;else if(c>letters[m].cp)l=m+1;
  else {
   for(int j=0;j<size;j++)for(int i=0;i<size;i++){
    int n=j*24/size*24+i*24/size,k=(letters[m].bits[n/4]>>((n%4)*2))&3;
    if(!k||(unsigned)(x+i)>=W||(unsigned)(y+j)>=W)continue;
    uint16_t *dst=&fb[(y+j)*W+x+i],bg=*dst;
    *dst=k==3?ink:((((ink>>11)*k+(bg>>11)*(3-k))/3)<<11)|(((((ink>>5)&63)*k+((bg>>5)&63)*(3-k))/3)<<5)|(((ink&31)*k+(bg&31)*(3-k))/3);
   }return;
  }
 }
}
static void text(int x,int y,int w,int size,unsigned ink,const char *s,int rows){
 int p=x;
 while(*s){
  int c=cpnext(&s),d=advance(c,size);
  if(p+d>x+w){if(--rows<=0)break;p=x;y+=size+4;}
  glyph(c,p+(d-size)/2,y,size,rgb(ink));p+=d;
 }
}
static void mid(int x,int y,int w,int sz,unsigned ink,const char *s){
 while(sz>13&&span(s,sz)>w-4)sz--;
 text(x+max2(0,(w-span(s,sz))/2),y,w,sz,ink,s,1);
}
static void btn(int x,int y,int w,int h,const char *s,bool hot){
 rect(x+4,y,w-8,h,hot?GOLD:0x975635);rect(x,y+4,w,h-8,hot?WARM:0x3b2527);
 rect(x+3,y+h-6,w-6,3,hot?0xb76429:0x160f14);
 int sz=h>=50?22:17;
 mid(x,y+(h-sz)/2-1,w,sz,hot?INK:GOLD,s);
}
static void say(const char *s,int pose,int ticks){snprintf(a.line,sizeof a.line,"%s",s);a.pose=pose;a.until=a.t+ticks;}
static int count(int i){int n=0;for(int k=0;k<save.total;k++)n+=save.ids[k]==i;return n;}
static void store(void){
#ifdef ESP_PLATFORM
 nvs_handle_t db;if(nvs_open("tailnote",NVS_READWRITE,&db)!=ESP_OK){say("这次只存在内存里。",3,25);return;}
 esp_err_t e=nvs_set_blob(db,"bar",&save,sizeof save);if(e==ESP_OK)e=nvs_commit(db);nvs_close(db);
 if(e!=ESP_OK)say("记录未保存，请检查存储。",3,25);
#endif
}
static void setup(void){
 save=(Saved){.tag=0x544e3031,.city=7,.heart=55};a.page=GUIDE;
#ifdef ESP_PLATFORM
 nvs_handle_t db;
 if(nvs_open("tailnote",NVS_READONLY,&db)==ESP_OK){
  Saved *loaded=malloc(sizeof(Saved));size_t n=sizeof save;
  if(loaded&&nvs_get_blob(db,"bar",loaded,&n)==ESP_OK&&n==sizeof save&&loaded->tag==save.tag&&loaded->total<=LIMIT&&loaded->last<=NUM&&loaded->city<13){
   bool ok=true;for(int j=0;j<loaded->total;j++)if(loaded->ids[j]>=NUM)ok=false;
   if(ok){save=*loaded;a.page=HOME;}
  }
  free(loaded);nvs_close(db);
 }
#else
 FILE *file=fopen(TN_ASSET_PATH,"rb");if(file){fseek(file,0,SEEK_END);long len=ftell(file);rewind(file);images=malloc(len);if(images&&fread(images,1,len,file)!=(size_t)len){free(images);images=NULL;}fclose(file);}
#endif
 a.seed=17+save.step; a.cur=save.last?(int)save.last-1:-1;a.cat=-1;
 say(welcome[save.city],0,0);
}
static void home(void){a.page=HOME;a.phase=0;say(welcome[save.city],0,0);}
static void list(int category){
 a.n=a.index=a.first=0;a.cat=category;
 for(int j=0;j<NUM;j++){
  int i=ordering[j];
  if((category<0||drinks[i].category==category)&&(!a.query[0]||strstr(drinks[i].code,a.query)))a.rows[a.n++]=i;
 }
 a.page=LIST;
}
static void card(int id,int origin){list(drinks[id].category);for(int k=0;k<a.n;k++)if(a.rows[k]==id)a.index=k;a.page=CARD;a.origin=origin;}
static void cabinet(void){a.page=SHELF;a.top=0;}
static void order(bool taste){
 int i=a.rows[a.index];home();a.cur=i;save.last=i+1;a.started=a.t;a.phase=1;a.tasting=taste;a.glasses=a.t;a.undo=0;a.level=0;
 if(taste)save.tastes[i]++;
 else{
  if(save.total==LIMIT){memmove(save.ids,save.ids+1,(LIMIT-1)*sizeof(uint16_t));save.total--;}
  save.ids[save.total++]=i;
 }
 say(drinks[i].cup<0?"听，冰块在摇壶里跳舞。":"这杯交给我，马上就好。",drinks[i].open,0);store();
}
static void done(void){
 a.phase=0;
 if(a.tasting)say(drinks[a.cur].line,drinks[a.cur].mood,19);
 else{char buf[140];snprintf(buf,sizeof buf,"%s，给你记好啦。",drinks[a.cur].name);say(buf,1,14);a.undo=a.t+70;}
}
static void quiz(void){
 a.page=QUIZ;a.q=(save.step*159+31)%NQUIZ;
 const struct Q *q=&questions[a.q];
 a.right=rng(3);a.options[a.right]=q->a;a.options[(a.right+1)%3]=q->b;a.options[(a.right+2)%3]=q->c;
}
static void pairs(void){
 a.page=PAIR;a.a=a.b=-1;a.matched=a.moves=a.freeze=0;
 int start=rng(NUM);for(int i=0;i<12;i++)a.match[i]=(start+(i%6)*61)%NUM;
 for(int i=11;i;i--){int j=rng(i+1),v=a.match[i];a.match[i]=a.match[j];a.match[j]=v;}
}

static void buttons(const char *l,const char *m,const char *r){
 btn(15,401,113,61,l,false);btn(138,401,204,61,m,true);btn(352,401,113,61,r,false);
}
static void choices(const char *l,const char *m,const char *r){
 const char *z[3]={l,m,r};for(int i=0;i<3;i++){
  btn(12+154*i,400,146,63,"",false);
  if(span(z[i],17)>140)text(18+154*i,410,136,16,GOLD,z[i],2);
  else mid(12+154*i,422,146,17,GOLD,z[i]);
 }
}
static void title(const char *s,const char *r){
 rect(0,0,480,57,0x281922);rect(0,56,480,2,0x824627);
 text(23,17,290,22,GOLD,s,1);if(r)btn(320,8,140,41,r,false);
}
static void bar(int pose,const char *message,const char *side,bool hide){
 picture(CITY+save.city,240,320,320);picture(CAT+pose,240,294,230);
 if(!hide&&a.cur>=0){
  const struct Drink *d=&drinks[a.cur];
  rect(388,300,72,4,0xf2a953);rect(392,298,64,3,0x532021);
  if(d->cup<0)picture(BOTTLE+a.cur,416,299,a.level==2?74:103);
  else{picture(BOTTLE+a.cur,366,299,116);picture(CUP+d->cup*3+a.level,427,299,89);}
 }
 rect(0,320,480,2,0x8c4d32);text(19,346,51,19,GOLD,"阿墨",1);
 int sz=span(message,18)>566?15:18;
 text(77,sz==15?327:336,288,sz,0xffeed9,message,sz==15?3:2);
 btn(382,335,80,47,side,false);
}
static void render(void){
 char buf[132];rect(0,0,480,480,BG);
 switch(a.page){
 case HOME:case GUIDE:
  bar(a.pose,a.line,a.phase?"跳过":a.undo>a.t?"撤销":"手记",a.phase==1||a.phase==2||(a.phase==3&&a.tasting));
  if(!a.phase){
   btn(13,9,86,38,cities[save.city],false);snprintf(buf,sizeof buf,"快乐 %d",save.heart);
   btn(174,10,132,36,buf,false);btn(365,9,102,38,"今日闲聊",false);
  }
  buttons("玩游戏","来一杯","对话");
  if(a.page==GUIDE){
   rect(36,104,408,179,WARM);rect(39,107,402,173,BG);
   mid(40,127,400,24,GOLD,"右滑看酒柜    左滑翻酒单");
   mid(40,175,400,19,0xffe7c1,"反向滑回吧台，酒卡左右翻页");
   mid(40,211,400,19,WARM,"下滑返回    ·    轻触开始");
  }
  break;
 case INDEX:
  title("酒单    ·    430 款","随手翻翻");
  rect(10,70,460,346,PAPER);rect(236,70,8,346,0xcda471);
  for(int c=0;c<14;c++){
   int x=c<7?20:250,y=76+c%7*48,n=0,first=-1;
   for(int j=0;j<NUM;j++)if(drinks[j].category==c){if(n==0)first=j;n++;}
   picture(BOTTLE+first,x+19,y+44,43);text(x+40,y+12,99,19,INK,cats[c],1);
   for(int j=46+span(cats[c],19);j<164;j+=5)rect(x+j,y+24,2,2,c==0||c==6?ROSE:0xc18341);
   snprintf(buf,sizeof buf,"%d",n);mid(x+162,y+13,44,17,RUST,buf);
  }
  btn(16,422,219,48,"查全部酒款",false);btn(244,422,220,48,"拼音首字母",false);break;
 case LIST:{
  snprintf(buf,sizeof buf,"%s   %d / %d",a.cat<0?"全部":cats[a.cat],a.n?a.first+1:0,a.n);title(buf,"搜索");
  for(int j=0;j<6&&a.first+j<a.n;j++){
   int i=a.rows[a.first+j],y=59+j*62;
   rect(12,y,456,61,j%2?0xf8e5c1:PAPER);picture(BOTTLE+i,45,y+59,57);
   text(79,y+8,333,19,INK,drinks[i].name,1);text(79,y+32,365,15,RUST,drinks[i].en,1);
   if(count(i)){snprintf(buf,sizeof buf,"%d次",count(i));mid(405,y+6,57,15,RUST,buf);}
  }
  if(!a.n)mid(0,203,480,18,GOLD,"没有找到，换几个首字母试试。");
  btn(16,434,145,42,"上一页",false);btn(168,434,144,42,"目录",false);btn(319,434,145,42,"下一页",false);break;}
 case CARD:case DETAIL:{
  int i=a.page==CARD?a.rows[a.index]:save.ids[a.detail];const struct Drink *d=&drinks[i];
  snprintf(buf,sizeof buf,"%s   %d / %d",cats[d->category],a.page==CARD?a.index+1:a.detail+1,a.page==CARD?a.n:save.total);title(buf,a.page==CARD?"目录":"酒柜");
  rect(10,68,460,344,PAPER);rect(234,68,8,344,0xceaa78);
  picture(BOTTLE+i,121,252,175);mid(15,264,214,22,INK,d->name);
  text(30,300,190,15,RUST,d->en,3);snprintf(buf,sizeof buf,"我记过 %d 次",count(i));mid(14,376,218,17,RUST,buf);
  text(255,88,190,18,RUST,d->cup<0?"配方":"产地与类型",1);
  text(255,117,192,16,INK,d->info,5);
  text(255,232,190,18,RUST,d->cup<0?"调法":"风味",1);
  text(255,263,190,16,INK,d->cup<0?d->method:d->flavor,5);
  snprintf(buf,sizeof buf,"阿墨尝过 %d 次",save.tastes[i]);mid(248,376,207,17,RUST,buf);
  if(a.page==CARD){
   mid(0,440,46,24,GOLD,"<");btn(49,419,172,52,"摆上吧台",false);btn(227,419,201,52,"今天喝这个",true);mid(432,440,46,24,GOLD,">");
  }else{btn(17,420,210,50,"看酒卡",false);btn(236,420,226,50,"回酒柜",true);}
  break;}
 case SHELF:{
  int y=291+a.top*97;
  for(int r=max2(0,a.top-2);r<=a.top+2;r++){
   int bottom=y-97*r;
   rect(0,bottom-97,480,96,0x381c1b);
   for(int j=0;j<8;j++){
    int i=r*8+j;rect(j*60+3,bottom-93,54,82,0x482320);
    if(i<save.total)picture(BOTTLE+save.ids[i],30+j*60,bottom-9,78);
   }
   rect(0,bottom-10,480,8,0x9a5128);rect(0,bottom-10,480,2,0xffb45b);
  }
  // The first row is at the bottom. Higher rows scroll down into view.
  if(!a.top){picture(RACK,240,480,189);picture(CAT+(a.t/17%3==2),224,468,180);
   int drink=10;for(int k=save.total-1;k>=0;k--)if(drinks[save.ids[k]].cup<0){drink=save.ids[k];break;}
   picture(BOTTLE+drink,362,472,84);
   if(!save.total)mid(0,132,480,18,GOLD,"选「今天喝这个」，把第一杯放上来。");
  }
  break;}
 case CITIES:case GAME:case CHOOSE:case ALBUM:case NOTES:{
  const char *games[]={"猜杯中物","翻牌配对","表情册","今日闲聊","换个城市","玩法说明"};
  const char *wants[]={"烟熏威士忌","清爽气泡","果香酸甜","苦甜草本","零酒精","随手翻翻","翻酒单","看酒柜"};
  title(a.page==CITIES?"窗外":a.page==GAME?"一起玩":a.page==ALBUM?"阿墨的表情":a.page==NOTES?"阿墨的手记":"想来点什么？","回吧台");
  if(a.page==ALBUM){
   for(int n=0;n<9;n++)picture(CAT+n,88+n%3*152,181+n/3*136,124);
  }else if(a.page==NOTES){
   int n=0;for(int i=0;i<NUM;i++)if(save.tastes[i]){
    if(n>=a.first&&n<a.first+6){int y=66+(n-a.first)*63;picture(BOTTLE+i,46,y+56,53);snprintf(buf,sizeof buf,"%s    %d 次",drinks[i].name,save.tastes[i]);text(86,y+16,370,18,GOLD,buf,1);}n++;
   }
   if(!n)mid(0,170,480,19,GOLD,"摆上吧台，阿墨就会写下第一篇手记。");
   a.n=n;
  }else{
   int num=a.page==CITIES?13:a.page==GAME?6:8;
   for(int k=0;k<num;k++)btn(18+(k%2)*226,72+k/2*56,219,49,a.page==CITIES?cities[k]:a.page==GAME?games[k]:wants[k],a.page==CITIES&&k==save.city);
   if(a.page==GAME){snprintf(buf,sizeof buf,"默契星  %d / %d",save.wins,NQUIZ);mid(0,282,480,22,GOLD,buf);picture(CAT+2,240,459,133);}
   if(a.page==CHOOSE)picture(CAT+8,240,466,152);
  }break;}
 case SEARCH:{
  title("拼音首字母 / 数字","查看结果");
  mid(0,74,480,22,GOLD,a.query[0]?a.query:"如 BF389 找奔富 389");
  for(int k=0;k<36;k++){buf[0]="ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789"[k];buf[1]=0;btn(12+k%6*76,113+k/6*50,71,46,buf,false);}
  btn(13,420,215,48,"退格",false);btn(234,420,228,48,"查看结果",true);break;}
 case QUIZ:case SCORE:{
  const struct Q *q=&questions[a.q];
  if(a.page==QUIZ){
   bar(0,q->prompt,"返回",true);if(q->visual)picture(BOTTLE+q->a,396,299,140);
   choices(drinks[a.options[0]].name,drinks[a.options[1]].name,drinks[a.options[2]].name);
  }else{
   snprintf(buf,sizeof buf,"%s%s！默契星 %d / %d",a.pick==a.right?"猜对了，":"答案是",drinks[q->a].name,save.wins,NQUIZ);
   bar(a.pick==a.right?6:5,buf,"返回",true);picture(BOTTLE+q->a,398,299,121);
   choices("下一题","看酒卡","回吧台");
  }break;}
 case TALK:{
  const char *const *s=stories[a.story];
  bar(a.answer?1:0,s[a.answer],"返回",false);
  choices(a.answer?"再聊一句":s[1],a.answer?"来一杯":s[3],"回吧台");break;}
 case PAIR:
  snprintf(buf,sizeof buf,"翻牌配对   %d 步",a.moves);title(buf,"回吧台");
  for(int j=0;j<12;j++){int x=15+j%4*114,y=73+j/4*124;bool up=(a.matched&(1<<j))||a.a==j||a.b==j;
   rect(x,y,105,115,up?PAPER:0x58332d);
   if(up)picture(BOTTLE+a.match[j],x+52,y+107,97);else mid(x,y+41,105,27,GOLD,"?");
  }
  if(a.matched==4095)btn(83,206,314,64,"配对成功！再玩一局",true);
  break;
 }
}

static void talk(void){a.page=TALK;a.story=save.story++%NSTORY;a.answer=0;store();}
static void recommend(int k){
 const char *keys[]={"烟熏","气泡","果","苦",""};
 if(k>=5){card(rng(NUM),CHOOSE);return;}
 int n=0,chosen=-1;
 for(int i=0;i<NUM;i++){
  const struct Drink *d=&drinks[i];
  if(k==0&&d->category!=1)continue;
  if(k==4&&d->category!=6)continue;
  if(strstr(d->flavor,keys[k])&&rng(++n)==0)chosen=i;
 }
 card(chosen<0?0:chosen,CHOOSE);
}
static void back(void){
 switch(a.page){
 case GUIDE:store();home();break;
 case LIST:a.page=INDEX;break;
 case SEARCH:list(a.cat);break;
 case CARD:a.page=a.origin;break;
 case DETAIL:cabinet();break;
 case PAIR:case QUIZ:case SCORE:case ALBUM:a.page=GAME;break;
 default:home();break;
 }
}
static void touch(int x,int y,int dx,int dy){
 if(a.page==GUIDE){back();return;}
 if(a.phase){done();return;}
 if(abs(dx)>45&&abs(dx)>abs(dy)){
  if(a.page==HOME){if(dx<0)a.page=INDEX;else cabinet();}
  else if(a.page==CARD&&a.n)a.index=(a.index+(dx<0?1:a.n-1))%a.n;
  else if(a.page==SHELF||dx>0)back();
  return;
 }
 if(abs(dy)>38){
  if(a.page==LIST||a.page==NOTES)a.first=max2(0,min2(a.n-1,a.first+(dy<0?6:-6)));
  else if(a.page==SHELF)a.top=max2(0,min2(max2(0,(save.total+7)/8-3),a.top+(dy<0?1:-1)));
  else if(dy>0)back();
  return;
 }
 int k=x/240+2*((y-72)/56),choice=min2(2,x/160);
 switch(a.page){
 case HOME:
  if(y<58){if(x<124)a.page=CITIES;else if(x>337)talk();else a.page=ALBUM;}
  else if(y>392){if(x<134)a.page=GAME;else if(x>346)talk();else a.page=CHOOSE;}
  else if(y>320&&x>370){
   if(a.undo>a.t&&save.total){save.total--;a.undo=0;say("已撤销，杯子还放在你手边。",1,15);store();}
   else{a.first=0;a.page=NOTES;}
  }else if(x>338&&a.cur>=0)card(a.cur,HOME);
  else{save.heart=min2(100,save.heart+1);say(a.pose?"靠窗的位子一直留给你。":"喵。右耳后面一点，就是这儿。",1+rng(8),11);}
  break;
 case INDEX:
  a.query[0]=0;
  if(y<60){if(x>305)card(rng(NUM),INDEX);else home();}
  else if(y>416){list(-1);if(x>240)a.page=SEARCH;}
  else list(x/240*7+min2(6,max2(0,(y-76)/48)));
  break;
 case LIST:
  if(y<58){if(x>290)a.page=SEARCH;else back();}
  else if(y>431){
   if(choice==1)back();else if(choice==0)a.first=max2(0,a.first-6);else if(a.first+6<a.n)a.first+=6;
  }else if(a.first+(y-58)/62<a.n){a.index=a.first+(y-58)/62;a.origin=LIST;a.page=CARD;}
  break;
 case SEARCH:{
  size_t n=strlen(a.query);
  if(y>=113&&y<413&&n<12){int j=min2(5,max2(0,(x-12)/76))+6*((y-113)/50);a.query[n]="ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789"[j];a.query[n+1]=0;}
  else if(y>413&&x<235){if(n)a.query[n-1]=0;}
  else if(y<58||y>413)list(a.cat);
  break;}
 case CARD:
  if(y<60){if(x>300)a.page=INDEX;else back();}
  else if(y>=415){if(x<49||x>428)a.index=(a.index+(x<49?a.n-1:1))%a.n;else order(x<224);}
  break;
 case SHELF:{
  int foot=291+97*a.top;
  if(y>=foot){home();break;}
  int j=(foot-y-1)/97*8+x/60;if(j<save.total){a.detail=j;a.page=DETAIL;}
  break;}
 case DETAIL:if(y>420&&x<225)card(save.ids[a.detail],DETAIL);else back();break;
 case CITIES:case GAME:case CHOOSE:case NOTES:case ALBUM:
  if(y<64){home();break;}
  if(a.page==CITIES){if(k>=0&&k<13){save.city=k;store();home();}}
  else if(a.page==CHOOSE&&k<8){if(k==6)a.page=INDEX;else if(k==7)cabinet();else recommend(k);}
  else if(a.page==GAME&&k<6){switch(k){case 0:quiz();break;case 1:pairs();break;case 2:a.page=ALBUM;break;case 3:talk();break;case 4:a.page=CITIES;break;case 5:a.page=GUIDE;break;}}
  else if(a.page==ALBUM){home();say("这张表情怎么样？",min2(8,x/160+(y-64)/136*3),18);}
  else if(a.page==NOTES){
   int n=a.first+(y-64)/63;for(int i=0;i<NUM;i++)if(save.tastes[i]&&!n--){card(i,HOME);break;}
  }
  break;
 case QUIZ:case SCORE:case TALK:
  if(y<392){if(y>=320&&x>366)home();break;}
  if(a.page==QUIZ){
   a.pick=choice;a.page=SCORE;save.step=(save.step+1)%NQUIZ;
   int mask=1<<(a.q%8);
   if(choice==a.right&&!(save.won[a.q/8]&mask)){save.won[a.q/8]|=mask;save.wins++;save.heart=min2(save.heart+3,100);}
   store();
  }else if(a.page==SCORE){if(choice==0)quiz();else if(choice==1)card(questions[a.q].a,SCORE);else home();}
  else if(choice==2)home();else if(!a.answer)a.answer=choice?4:2;else if(choice==0)talk();else a.page=CHOOSE;
  break;
 case PAIR:{
  if(y<64){home();break;}if(a.matched==4095){pairs();break;}
  int j=max2(0,(x-15)/114)+max2(0,(y-73)/124)*4;
  if(j>=12||a.freeze||j==a.a||(a.matched&(1<<j)))break;
  if(a.a<0)a.a=j;
  else{a.moves++;a.b=j;if(a.match[a.a]==a.match[j]){a.matched|=(1<<j)|(1<<a.a);a.a=a.b=-1;}else a.freeze=a.t+4;}
  break;}
 }
}
static bool tick(void){
 a.t++;
 if(a.page==PAIR&&a.freeze&&a.t>=a.freeze){a.freeze=0;a.a=a.b=-1;return true;}
 if(a.page==SHELF)return a.t%17==0;
 if(a.page!=HOME)return false;
 if(a.phase){
  int dt=a.t-a.started;
  if(dt>=12)done();
  else if(dt==4){a.phase=2;a.pose=drinks[a.cur].pour;}
  else if(dt==8){a.phase=3;a.pose=a.tasting?14:20;say(a.tasting?"让我先尝一小口。":"好啦，放在你手边。",a.pose,0);}
  else return false;
  return true;
 }
 int l=a.t-a.glasses>=7500?2:a.t-a.glasses>=3000?1:0;
 if(a.level!=l){a.level=l;return true;}
 if(a.until&&a.t>=a.until){say(welcome[save.city],0,0);return true;}
 if(a.t%51==0&&!a.until){a.pose=rng(2)?1:8;a.until=a.t+8;return true;}
 return a.t==a.undo;
}
#ifndef TEST_UI
struct app_hello{esp_gsp_handle_t ui;void *timer;esp_gsp_err_t err;};
static void draw(const esp_gsp_canvas_surface_t *dst,void *ctx){
 (void)ctx;
 for(int j=0;j<dst->height;j++){
  uint16_t *src=fb+(dst->y+j)*W+dst->x;
  unsigned char *row=(unsigned char *)dst->pixels+j*dst->stride_bytes;
  if(dst->pixel_format==ESP_GSP_CANVAS_PIXEL_RGB565)memcpy(row,src,dst->width*2);
  else for(int i=0;i<dst->width;i++){uint16_t c=src[i];row[i*3]=(c&31)<<3;row[i*3+1]=((c>>5)&63)<<2;row[i*3+2]=(c>>11)<<3;}
 }
}
static void repaint(struct app_hello *s){
 render();s->err=esp_gsp_canvas_invalidate(s->ui,0);
}
static void point(esp_gsp_handle_t ui,int32_t x,int32_t y,bool pressed,void *ctx){
 (void)ui;
 if(pressed){if(!a.down){a.sx=x;a.sy=y;a.down=1;}a.x=x;a.y=y;}
 else if(a.down){a.down=0;touch(a.sx,a.sy,a.x-a.sx,a.y-a.sy);repaint(ctx);}
}
static void clock_tick(esp_gsp_handle_t ui,void *ctx){(void)ui;if(tick())repaint(ctx);}
esp_gsp_err_t app_hello_create(esp_gsp_handle_t ui,app_hello_handle_t *out){
 static struct app_hello s;
 s.ui=ui;
#ifdef ESP_PLATFORM
 fb=heap_caps_malloc(W*W*2,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);
#else
 fb=malloc(W*W*2);
#endif
 if(!fb)return ESP_GSP_ERR_NO_MEM;
 setup();
#ifndef ESP_PLATFORM
 if(!images)return ESP_GSP_ERR_NO_MEM;
#endif
 render();
 s.err=esp_gsp_canvas_set_draw_cb(ui,0,draw,&s);
 if(!s.err)s.err=esp_gsp_set_pointer_observer(ui,point,&s);
 if(!s.err){s.timer=esp_gsp_timer_create(ui,200,clock_tick,&s);if(!s.timer)s.err=ESP_GSP_ERR_NO_MEM;}
 *out=&s;return s.err;
}
esp_gsp_err_t app_hello_read(app_hello_handle_t h,app_hello_snapshot_t *o){
 if(!h||!o)return ESP_GSP_ERR_INVALID_ARG;
 o->count=save.total;o->celebrating=a.phase!=0;o->last_error=h->err;return ESP_GSP_OK;
}
esp_gsp_err_t app_hello_destroy(app_hello_handle_t *h){
 if(!h||!*h)return ESP_GSP_OK;
 struct app_hello *s=*h;
 esp_gsp_set_pointer_observer(s->ui,NULL,NULL);
 if(s->timer)esp_gsp_timer_delete(s->ui,s->timer);
 esp_gsp_canvas_stop(s->ui,0);
#ifndef ESP_PLATFORM
 free(images);
#endif
 free(fb);*h=NULL;return ESP_GSP_OK;
}
#endif
