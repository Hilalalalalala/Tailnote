// Tailnote, 480x480. Shared by the board, GSP host and the headless interaction test.
#include <stdint.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <time.h>
#include "db.h"
#include "pictures.h"
#include "letters.h"
#include "location.h"
#include "power_guard.h"
#ifdef ESP_PLATFORM
#define battery (*power_board_state())
#else
static PowerGuard battery;
#endif
static bool warned;
static int hint_until;

#ifndef TEST_UI
#include "app_hello.h"
#include "bundle_gsp.h"
#endif
#ifdef ESP_PLATFORM
#include "esp_heap_caps.h"
#include "esp_timer.h"
#include "nvs.h"
extern const unsigned char images[] asm("_binary_pictures_bin_start");
#else
static unsigned char *images;
#endif
enum Page {HOME,INDEX,LIST,CARD,SHELF,CITIES,GAME,TALK,QUIZ,SCORE,PAIR,SEARCH,DETAIL,CHOOSE,GUIDE,ALBUM,NOTES,ACT,REACT,DIARY,HEART,REMOVE,LOCATE,GEO,CLEAR_RACK};
#define LIMIT 1024
// The low twelve bits store encountered expressions. Keep the 1.1 archive layout.
#define GOLD_CUP (1u<<14)
#define RACK_CLOSED (1u<<15)
#define MILESTONE 1000
#define W 480
#define BG 0x1d1620
#define GOLD 0xffda98
#define WARM 0xf9b153
#define PAPER 0xffefce
#define INK 0x412020
#define RUST 0xa15532
#define ROSE 0xf57c85
// Scene indices are permanent. Older cabinet entries use index + 1, or 0 for unknown.
enum { ORIGINAL_SCENES=13, SCENE_COUNT=sizeof cities/sizeof cities[0], LOC_TIMEOUT_MS=40000 };
_Static_assert(sizeof welcome/sizeof welcome[0]==SCENE_COUNT,"Missing scene greeting");
typedef struct {uint32_t tag;uint16_t ids[LIMIT],tastes[NUM],total,city,last,step,wins,story,heart;unsigned char won[56]; uint16_t seen,best; unsigned char place[LIMIT],chat[32],chatHead,chatCount,follow;} Saved;
static Saved save;
static struct {
 int page,cat,rows[NUM],n,index,first,cur,origin,top,detail;
 int pose,t,until,phase,started,tasting,level,undo;
 int64_t served_ms,scan_started_ms;
 int q,options[3],right,pick,story,answer,match[12],a,b,matched,moves,freeze;
 int sx,sy,x,y,down,album,seed,location,coord,invalid,warm,dragged,dragTop;
 LocationStatus locating;
 int cleaned,confirmFrom,award,companion,lastStage,chatStyle,window_light;
 char coords[2][12];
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
static void say(const char *s,int pose,int ticks){snprintf(a.line,sizeof a.line,"%s",s);a.pose=pose;a.until=ticks?a.t+ticks:0;}
static int count(int i){int n=0;for(int k=0;k<save.total;k++)n+=save.ids[k]==i;return n;}
static void store(void){
#ifdef ESP_PLATFORM
 nvs_handle_t db;if(nvs_open("tailnote",NVS_READWRITE,&db)!=ESP_OK){say("这次只存在内存里。",3,25);return;}
 esp_err_t e=nvs_set_blob(db,"bar2",&save,sizeof save);if(e==ESP_OK)e=nvs_commit(db);nvs_close(db);
 if(e!=ESP_OK)say("记录未保存，请检查存储。",3,25);
#endif
}
static void home(void);

// The 1.0 records used a fixed 430-entry taste array. Preserve IDs and journal order.
#define OLD_COUNT 430
typedef struct {uint32_t tag;uint16_t ids[LIMIT],tastes[OLD_COUNT],total,city,last,step,wins,story,heart;unsigned char won[56];} SavedV1;
static bool load_archive(const void *data,size_t len){
 if(len==sizeof(SavedV1)){
  const SavedV1 *old=data;
  if(old->tag!=0x544e3031||old->total>LIMIT||old->last>OLD_COUNT||old->city>=ORIGINAL_SCENES)return false;
  for(int j=0;j<old->total;j++)if(old->ids[j]>=OLD_COUNT)return false;
  memcpy(save.ids,old->ids,sizeof old->ids);memcpy(save.tastes,old->tastes,sizeof old->tastes);
  save.total=old->total;save.city=old->city;save.last=old->last;save.step=old->step;
  save.wins=old->wins;save.story=old->story;save.heart=old->heart;memcpy(save.won,old->won,sizeof old->won);
 }else if(len==sizeof(Saved)){
  const Saved *s=data;
  if(s->tag!=0x544e3032||s->total>LIMIT||s->last>NUM||s->city>=SCENE_COUNT||s->chatHead>=32||s->chatCount>32)return false;
  for(int j=0;j<s->total;j++)if(s->ids[j]>=NUM)return false;
  save=*s;
 }else return false;
 if(save.total>=MILESTONE)save.seen|=GOLD_CUP;
 if(save.total>=LIMIT)save.seen|=RACK_CLOSED;
 a.page=HOME;return true;
}
static int drink_city(int i){
 const struct Drink *d=&drinks[i];
 if(strstr(d->info,"苏格兰")||strstr(d->info,"爱尔兰"))return 3;
 if(strstr(d->info,"日本"))return d->category==12?5:0;
 if(strstr(d->info,"法国")||d->category==7||d->category==4)return 4;
 if(strstr(d->info,"中国"))return 1;
 if(strstr(d->info,"美国"))return 6;
 static const int themed[]={6,2,1,5,4,0};
 return d->cup<0?themed[i%6]:2;
}
static const int cityOrder[]={7,8,2,13,10,1,11,16,9,12,15,17,14,19,18,21,0,5,20,3,4,6};
_Static_assert(sizeof cityOrder/sizeof cityOrder[0]==SCENE_COUNT,"Missing scene button");
typedef struct {const char *name;int lat,lon;} Place;
static const Place scene_coords[]={
 {"东京",3567,13969},{"上海",3123,12147},{"香港",2232,11417},{"爱丁堡",5595,-319},{"巴黎",4886,235},{"京都",3501,13577},{"纽约",4071,-7401},
 {"深圳",2254,11406},{"广州",2313,11326},{"重庆",2956,10655},{"北京",3990,11641},{"杭州",3027,12016},{"成都",3057,10407},
 {"澳门",2219,11354},{"厦门",2448,11809},{"长沙",2823,11294},{"南京",3206,11880},{"武汉",3059,11431},{"西安",3434,10894},{"青岛",3607,12038},
 {"伦敦",5151,-13},{"吉隆坡",314,10169}
};
_Static_assert(sizeof scene_coords/sizeof scene_coords[0]==SCENE_COUNT,"Missing scene coordinates");
static const Place nearby[]={
 {"东莞",2302,11375},{"珠海",2227,11358},{"惠州",2309,11442},{"佛山",2302,11312},{"中山",2252,11339},{"澳门",2219,11354},
 {"南宁",2282,10837},{"厦门",2448,11809},{"长沙",2823,11294},{"汕头",2335,11668},{"海口",2002,11035},{"三亚",1825,10951},
 {"苏州",3130,12059},{"南京",3206,11880},{"宁波",2987,12155},{"无锡",3149,12031},{"温州",2800,12070},{"武汉",3059,11431},
 {"西安",3434,10894},{"昆明",2504,10271},{"贵阳",2658,10671},{"郑州",3475,11362},{"福州",2608,11930},{"台北",2503,12156},
 {"天津",3912,11720},{"青岛",3607,12038},{"济南",3665,11712},{"大连",3891,12161},{"沈阳",4181,12343},{"哈尔滨",4575,12664},
 {"合肥",3182,11723},{"南昌",2868,11586},{"太原",3787,11255},{"拉萨",2965,9114},{"兰州",3606,10383},{"乌鲁木齐",4383,8762}
};
static int nearest_scene(int lat,int lon){
 const double unit=0.00017453292519943296;
 int best=0;double score=-2;
 for(int i=0;i<SCENE_COUNT;i++){
  const Place *p=scene_coords+i;
  double s=sin(lat*unit)*sin(p->lat*unit)+cos(lat*unit)*cos(p->lat*unit)*cos((lon-p->lon)*unit);
  if(s>score){score=s;best=i;}
 }
 return best;
}
static const char *const faceName[]={"微醺","眯眼笑","酸到眯眼","星星眼","辛香上头","犯困","精神满格","转圈圈","碰爪","害羞","摇壶","擦杯"};
static const int facePose[]={3,1,5,6,5,4,2,3,2,3,7,8};
static const char *const faceLine[]={
 "咦，窗外怎么有两座塔？嗝……这件事不许写进手记。","舒服。我的胡子都翘起来了。","柠檬偷袭！我的鼻子都快缩进去了。",
 "这里面装了好多小星星。能捞一颗给我吗？","阿嚏！刚才那是胡椒，还是我的胡子在挠鼻子？","我没睡着，只是把眼睛放下来歇一会儿……",
 "现在我能听见第三条街上那盏灯在响。","哎，星星怎么还在转？我先趴一会儿。","来，碰个爪。你今天辛苦啦。","别看啦，耳朵尖都红了。","听到冰块了吗？这首曲子叫作下班。","擦到能照见你的笑脸，就算干净啦。"
};
static int reaction(int i){
 static const int special[]={0,1,4,1,0,2,3,7,2,7,3,0,6,3};
 if(i<14)return special[i];
 const char *f=drinks[i].flavor;
 if(strstr(f,"烟熏")||strstr(f,"泥煤"))return 0;
 if(strstr(f,"酸")||strstr(f,"青柠")||strstr(f,"柠檬"))return 2;
 if(strstr(f,"气泡")||strstr(f,"清爽"))return 3;
 if(strstr(f,"胡椒")||strstr(f,"姜")||strstr(f,"香料"))return 4;
 if(strstr(f,"咖啡"))return 6;
 if(strstr(f,"奶油")||strstr(f,"杏仁"))return 5;
 if(strstr(f,"草本")||strstr(f,"微苦"))return 7;
 return 1;
}
static void select_face(int k){
 a.page=ACT;a.album=k;save.seen|=1u<<k;store();say(faceLine[k],facePose[k],0);
}
static void follow_scene(int i){save.city=i;save.follow=0;store();home();}
// The bottom row and bartender start in view. Pull the cabinet down to reveal higher rows.
static int shelfScroll(int base,int distance){
 int end=max2(0,((save.total+7)/8-3)*97);
 return min2(end,max2(0,base+distance));
}
static bool shelfDrag(int x,int y){
 if(a.page!=SHELF||(!a.dragged&&(abs(y-a.sy)<=15||abs(y-a.sy)<=abs(x-a.sx))))return false;
 a.dragged=1;
 int v=shelfScroll(a.dragTop,y-a.sy);
 if(a.top==v)return false;
 a.top=v;
 return true;
}
static void remove_entry(void){
 if(a.detail<0||a.detail>=save.total)return;
 int j=a.detail;
 memmove(save.ids+j,save.ids+j+1,(save.total-j-1)*sizeof(save.ids[0]));
 memmove(save.place+j,save.place+j+1,save.total-j-1);
 save.total--;save.ids[save.total]=0;save.place[save.total]=0;
 a.undo=0;a.page=SHELF;a.top=shelfScroll(a.top,0);store();
}


#if defined(TAILNOTE_CLEAR_TEST_ONCE) || defined(TEST_UI)
static void clear_test_data(void){
 uint16_t city=save.city;
 unsigned char follow=save.follow;
 memset(&save,0,sizeof save);
 save.tag=0x544e3032;save.city=city;save.follow=follow;save.heart=55;
}
#endif
#if defined(ESP_PLATFORM) && defined(TAILNOTE_CLEAR_TEST_ONCE)
static void clear_test_once(void){
 nvs_handle_t db;
 if(nvs_open("tailnote",NVS_READWRITE,&db)!=ESP_OK)return;
 uint8_t done=0;
 if(nvs_get_u8(db,"reset111",&done)==ESP_ERR_NVS_NOT_FOUND){
  // Only remove Tailnote app data. Never erase the partition or shared settings.
  clear_test_data();
  esp_err_t err=nvs_erase_key(db,"bar");
  if(err==ESP_ERR_NVS_NOT_FOUND)err=ESP_OK;
  if(err==ESP_OK)err=nvs_set_blob(db,"bar2",&save,sizeof save);
  if(err==ESP_OK)err=nvs_commit(db);
  size_t len=sizeof save;
  Saved *check=malloc(len);
  if(err==ESP_OK&&check&&nvs_get_blob(db,"bar2",check,&len)==ESP_OK&&len==sizeof save&&
     memcmp(check,&save,len)==0&&nvs_set_u8(db,"reset111",1)==ESP_OK&&nvs_commit(db)==ESP_OK){
   a.page=HOME;
   a.cleaned=1;
  }else a.cleaned=-1;
  free(check);
 }
 nvs_close(db);
}
#endif
static int64_t drink_clock_ms(void);
static bool locating(void){
 return a.locating==LOC_SEARCH||a.locating==LOC_CLOCK||a.locating==LOC_REQUEST;
}
static void start_location(void){
 if(battery.eco){a.location=0;a.page=LOCATE;a.locating=LOC_OFFLINE;return;}
 a.location=0;a.page=LOCATE;a.locating=LOC_SEARCH;a.scan_started_ms=drink_clock_ms();
 scene_scan_start();
}
static void setup(void){
 save=(Saved){.tag=0x544e3032,.city=7,.heart=55};a.page=GUIDE;
#ifdef ESP_PLATFORM
 nvs_handle_t db;
 if(nvs_open("tailnote",NVS_READONLY,&db)==ESP_OK){
  Saved *loaded=malloc(sizeof(Saved));size_t n=sizeof save;
  if(loaded){
   esp_err_t read=nvs_get_blob(db,"bar2",loaded,&n);
   if(read==ESP_ERR_NVS_NOT_FOUND){n=sizeof save;read=nvs_get_blob(db,"bar",loaded,&n);}
   if(read==ESP_OK)load_archive(loaded,n);
  }
  free(loaded);nvs_close(db);
 }
#ifdef TAILNOTE_CLEAR_TEST_ONCE
 clear_test_once();
#endif
#else
 FILE *file=fopen(TN_ASSET_PATH,"rb");if(file){fseek(file,0,SEEK_END);long len=ftell(file);rewind(file);images=malloc(len);if(images&&fread(images,1,len,file)!=(size_t)len){free(images);images=NULL;}fclose(file);}
#endif
 a.served_ms=drink_clock_ms()-900000;a.level=2;a.chatStyle=5;
 a.seed=17+save.step; a.cur=save.last?(int)save.last-1:-1;a.cat=-1;
 say(welcome[save.city],0,0);
#if defined(ESP_PLATFORM) && defined(TAILNOTE_SCAN_ONCE)
 // An explicit deployment option. Mark before connecting to prevent reboot loops.
 if(nvs_open("tailnote",NVS_READWRITE,&db)==ESP_OK){
  uint8_t tried=0;
  bool first=nvs_get_u8(db,"scan111",&tried)==ESP_ERR_NVS_NOT_FOUND;
  bool run=first&&nvs_set_u8(db,"scan111",1)==ESP_OK&&nvs_commit(db)==ESP_OK;
  nvs_close(db);
  if(run)start_location();
 }
#endif
}
static void home(void){a.page=HOME;a.phase=0;say(welcome[save.city],0,0);}
static bool english(const char *name,const char *key){
 char code[128];int n=0;
 while(*name&&n<127){unsigned char v=*name++;if(v>='a'&&v<='z')v-=32;
  if((v>='A'&&v<='Z')||(v>='0'&&v<='9'))code[n++]=v;}
 code[n]=0;return strstr(code,key)!=NULL;
}
static void list(int category){
 a.n=a.index=a.first=0;a.cat=category;
 for(int j=0;j<NUM;j++){
  int i=ordering[j];
  if((category<0||drinks[i].category==category)&&(!a.query[0]||strstr(drinks[i].code,a.query)||english(drinks[i].en,a.query)))a.rows[a.n++]=i;
 }
 a.page=LIST;
}
static void card(int id,int origin){a.query[0]=0;list(drinks[id].category);for(int k=0;k<a.n;k++)if(a.rows[k]==id)a.index=k;a.page=CARD;a.origin=origin;}
static void cabinet(void){a.page=SHELF;a.top=0;}
static bool full(void){return save.total>=LIMIT||(save.seen&RACK_CLOSED);}
static void confirm_clear(void){a.confirmFrom=a.page;a.page=CLEAR_RACK;}
static void clear_cabinet(void){
 memset(save.ids,0,sizeof save.ids);memset(save.place,0,sizeof save.place);
 save.total=0;save.last=0;save.seen&=~RACK_CLOSED;
 a.cur=-1;a.companion=0;a.undo=0;a.top=0;a.award=0;a.detail=-1;
 home();say("酒柜收拾好了，手记还在。",1,20);store();
}
static int64_t drink_clock_ms(void){
#ifdef ESP_PLATFORM
 return esp_timer_get_time()/1000;
#else
 return (int64_t)a.t*200;
#endif
}
static int drink_level(int64_t elapsed){
 return elapsed>=900000?2:elapsed>=300000?1:0;
}
static void order(bool taste){
 if(!taste&&full()){confirm_clear();return;}
 a.award=0;
 int i=a.rows[a.index];if(save.follow)save.city=drink_city(i);home();a.cur=i;save.last=i+1;a.started=a.t;a.phase=1;a.tasting=taste;a.companion=0;a.served_ms=drink_clock_ms();a.undo=0;a.level=0;
 if(taste){if(save.tastes[i]<65535)save.tastes[i]++;save.seen|=1u<<reaction(i);}
 else{
  save.place[save.total]=save.city+1;save.ids[save.total++]=i;
  if(save.total==MILESTONE&&!(save.seen&GOLD_CUP)){save.seen|=GOLD_CUP;a.award=1;}
  if(save.total==LIMIT)save.seen|=RACK_CLOSED;
 }
 say(drinks[i].cup<0?"听，冰块在摇壶里跳舞。":"这杯交给我，马上就好。",drinks[i].open,0);store();
}
static const char *const beside[3][6]={
 {"这杯我陪你，慢慢来。","你的杯子在这儿。我的？是牛奶。","今晚坐这儿吧，窗边的位置给你留着呢。","我陪你喝完这一杯。今天过得怎么样？","来，碰个杯。小心，别碰到我的胡子。","我把爪子擦干净啦。想握一会儿吗？"},
 {"还剩半杯。你慢慢说，我听着。","你看窗外那盏灯，像不像一颗小星星？","还剩半杯呢。要不要听我讲讲今天的事？","我把水也放在手边了，歇一会儿吧。","不想说话也行，我陪你看会儿夜景。","你慢慢坐，我在这儿打个小呼噜。"},
 {"杯子空啦。要不要换杯水，聊会儿天？","喝完这一杯，我还能给你调杯青柠苏打。","杯子我来收。想再来一杯，还是聊聊天？","再坐一会儿吧。我的猫爪还暖着呢。","杯子空了，陪你的时间还没到点。","下次还给你留这张椅子，好不好？"}
};
static void company(int stage){
 int k=(a.chatStyle+6-stage)%6;
 say(beside[stage][k],stage==1?0:1,45);
 a.lastStage=stage;
}
static void done(void){
 a.phase=0;a.served_ms=drink_clock_ms();a.level=0;
 a.companion=1;a.lastStage=0;a.chatStyle=(a.chatStyle+1)%6;
 if(a.tasting){a.album=reaction(a.cur);a.page=REACT;if(a.album==0||a.album==7)a.warm=a.t+120;say(drinks[a.cur].line,facePose[a.album],0);}
 else if(a.award){say("第一千条回忆！我把纪念金杯摆在吧台啦。",7,40);a.undo=a.t+70;}
 else if(full()){say("酒柜装满啦。清空后才能再记一笔。",1,32);a.undo=0;}
 else{company(0);a.undo=a.t+70;}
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
static void vessel(int,int,int,int);
// Overlay the lower half of the original pour on the matching empty glass.
static void bar_glass(int type,int level){
 const int id=CUP+type*3;
 if(type<0||type>=20)return;
 if(type==4||type==9){
  // Glazed cups obscure a side view. Indicate liquid with a recessed meniscus.
  picture(id+2,427,299,89);
  int cy=type==4?262:270;
  int radius=level==0?15:level==1?11:0;
  for(int y=-4;y<=4;y++){
   int edge=16-y*y*7/10;
   rect(427-edge,cy+y,2*edge+1,1,y<0?0x60546c:0xb2a8a6);
   int dy=y-(level==1?1:0),w=radius-dy*dy*(level==0?1:2);
   if(w>0)rect(427-w,cy+y,2*w+1,1,dy<0?0x64bad6:0xa9e7f6);
  }
  if(!level){rect(417,cy-2,13,2,0xfffee1);rect(433,cy+2,4,1,0xffffff);}
  if(level==1)rect(422,cy+1,7,1,0xfffee1);
  return;
 }
 picture(id+(level?2:0),427,299,89);
 if(level!=1)return;
 static const unsigned char waterline[]={65,60,65,70,0,39,40,34,34,0,42,66,49,50,54,58,57,59,50,52};
 const struct Pic *p=&art[id];
 const uint16_t *pal=(const uint16_t *)(images+p->pos);
 const unsigned char *data=images+p->pos+512;
 for(int y=waterline[type];y<89;y++){
  for(int x=0;x<89;x++){
   int q=data[(y*p->h/89)*p->w+x*p->w/89];
   if(q)fb[(210+y)*W+383+x]=pal[q];
  }
 }
}
// All transitions are in UTC. The Sunday on or after first_day is the
// second Sunday for 8, and the last Sunday of March/October for 25.
static bool past_sunday(const struct tm *utc,int month,int first_day,int hour){
 if(utc->tm_mon+1!=month)return utc->tm_mon+1>month;
 int sunday=utc->tm_mday-utc->tm_wday;
 if(!utc->tm_wday&&utc->tm_hour<hour)sunday-=7;
 return sunday>=first_day;
}
static int scene_offset(int city,const struct tm *utc){
 switch(city){
 case 0:case 5:return 9; // Tokyo, Kyoto
 case 3:case 4:case 20: // Edinburgh, Paris, London
  return (city==4)+(past_sunday(utc,3,25,1)&&!past_sunday(utc,10,25,1));
 case 6: // New York
  return -5+(past_sunday(utc,3,8,7)&&!past_sunday(utc,11,1,6));
 default:return 8; // Mainland China, Hong Kong, Macao and Kuala Lumpur
 }
}
#ifdef TAILNOTE_TEST_TIME
static time_t test_utc;
#endif
static int scene_light(int city){
#ifdef TAILNOTE_TEST_TIME
 time_t now=test_utc;
#else
 time_t now=time(NULL);
#endif
 if(now<=1735689600)return 0; // Same clock validity threshold as location.c
 struct tm utc;
#ifdef ESP_PLATFORM
 if(!gmtime_r(&now,&utc))return 0;
#else
 const struct tm *p=gmtime(&now);if(!p)return 0;utc=*p;
#endif
 int hour=(utc.tm_hour+scene_offset(city,&utc)+24)%24;
 return hour<5||hour>=19?0:hour<9?1:hour<16?2:3;
}
// The shelf and counter are stored once. All other views contain just the window.
// Decode directly into the display buffer. Temporary storage is one RGB565 palette.
#define BAR_FRAME (CITY+7)
_Static_assert(CITY_EXT+SCENE_COUNT-ORIGINAL_SCENES==CITY_DAY,"Unexpected scene count");
_Static_assert(CITY_DAY+8==sizeof art/sizeof art[0],"Missing light variants");
static uint16_t lit_colour(uint16_t c,int mode){
 int r=(c>>11)*255/31,g=((c>>5)&63)*255/63,b=(c&31)*255/31;
 int y=(3*r+6*g+b)/10;
 // Retain ink outlines, lit windows and highlights when remapping the sky.
 int k=min2(180,min2(y*4,2*(255-y)));
 if(mode==1){r+=(k*(255-r))>>9;g+=(k*(189-g))>>9;b+=(k*(202-b))>>9;}
 if(mode==2){r+=(k*(159-r))>>9;g+=(k*(222-g))>>8;b+=(k*(255-b))>>8;}
 if(mode==3){r+=(k*(255-r))>>8;g+=(k*(129-g))>>9;b+=(k*(96-b))>>9;}
 return (uint16_t)(((r>>3)<<11)|((g>>2)<<5)|(b>>3));
}
static void draw_window(int id,int mode){
 // Bespoke sunlit scenes. Other cities use a per-time palette on the original scene.
 const int day_city[]={7,8,18,21,20,3};
 if(mode&&save.city==7){
  id=CITY_DAY+(mode==1?6:mode==3?7:0);mode=0;
 }else if(mode==1||mode==2){
  for(int i=1;i<6;i++)if(save.city==day_city[i]){
   id=CITY_DAY+i;if(mode==2)mode=0;break;
  }
 }
 const struct Pic *frame=&art[BAR_FRAME],*p=&art[id];
 const unsigned char *base=images+frame->pos,*src=images+p->pos;
 const uint16_t *pal=(const uint16_t *)base,*orig=(const uint16_t *)src;
 uint16_t light[256];
 if(mode)for(int i=0;i<256;i++)light[i]=lit_colour(orig[i],mode);
 for(int y=0;y<320;y++){
  const unsigned char *bg=base+512+W*y;
  uint16_t *dst=fb+y*W;
  for(int x=0;x<(y>=230?W:72);x++)dst[x]=pal[bg[x]];
  if(y>=230)continue;
  const unsigned char *row=src+512+(id==BAR_FRAME?W*y+72:(y*p->h/230)*p->w);
  // Protect the two lamps, mullions and shaker from the daylight grade.
  int start=y<63?121:72,end=y<63?395:(y>=178?433:W);
  for(int x=72,t=0;x<W;x++,t+=p->w){
   int index=row[p->w==384?t/408:x-72];
   dst[x]=(mode&&x>=start&&x<end&&(y<38||y>45)&&(x<354||x>360))?light[index]:orig[index];
  }
 }
}
static void bar(int pose,const char *message,const char *side,bool hide){
 int scene=save.city<ORIGINAL_SCENES?CITY+save.city:CITY_EXT+save.city-ORIGINAL_SCENES;
 a.window_light=scene_light(save.city);
 draw_window(scene,a.window_light);picture(CAT+pose,240,294,230);
 if(!hide&&a.cur>=0){
  if(!a.phase)a.level=drink_level(drink_clock_ms()-a.served_ms);
  const struct Drink *d=&drinks[a.cur];
  rect(388,300,72,4,0xf2a953);rect(392,298,64,3,0x532021);
  if(d->cup<0)vessel(a.cur,416,299,103);
  else{vessel(a.cur,366,299,116);bar_glass(d->cup,a.level);}
 }
 rect(0,320,480,2,0x8c4d32);text(19,346,51,19,GOLD,"阿墨",1);
 int sz=span(message,18)>566?15:18;
 text(77,sz==15?327:336,288,sz,0xffeed9,message,sz==15?3:2);
 btn(382,335,80,47,side,false);
}

// The packed table is indexed by the persistent drink ID (independent of menu sort).
// Each row stores a left transparent margin, count and the palette indices in between.
static void vessel(int id,int cx,int foot,int height){
 if(id<0||id>=NUM)return;
 const struct Sprite *p=bottles+id;
 if(!p->w||!p->h||height<1)return;
 int fill=(height==103&&drinks[id].cup<0)?a.level:0;
 int limit=height==79?57:height==43?32:height==57||height==53?62:height==116?101:height==103?98:height==97?98:height>=160?184:125;
 int width=max2(1,(height*p->w+p->h/2)/p->h);
 if(width>limit){height=max2(1,limit*p->h/p->w);width=limit;}
 int left=cx-width/2,top=foot-height;
 if(foot<=0||top>=W||left>=W||left+width<=0)return;
 const uint16_t *pal=(const uint16_t *)(images+p->pos);
 const uint8_t *row=images+p->pos+p->colors*2;
 int src=0,rim=0,base=p->h-1;
 if(fill){
  int widest=0,length[256]={0};
  const uint8_t *line=row;
  for(int k=0;k<p->h;k++){
   int n=line[1];length[k]=n;widest=max2(widest,n);
   line+=2+(p->colors<=128?n-n/8:n);
  }
  while(rim<base&&length[rim]*3<widest*2)rim++;
  for(int k=rim+3;k+5<p->h;k++){
   if(length[k]*4<widest&&length[k+1]*4<widest&&length[k+2]*4<widest){base=k;break;}
  }
  if(base-rim<8){rim=0;base=p->h-1;}
 }
 for(int y=max2(0,-top);y<min2(height,W-top);y++){
  int line=y*p->h/height;
  while(src<line){int n=row[1];row+=2+(p->colors<=128?n-n/8:n);src++;}
  int l=row[0],end=l+row[1];
  int l0=max2(-left,(l*width+p->w-1)/p->w);
  int l1=min2(W-left,(end*width+p->w-1)/p->w);
  for(int x=l0;x<l1;x++){
   int off=x*p->w/width-l,q;
   if(p->colors<=128){
    // Seven bits per pixel. Each scanline starts on a byte boundary.
    int bit=off*7,shift=bit&7;
    const uint8_t *pair=row+2+(bit>>3);
    unsigned word=pair[0];
    if(shift>1)word|=(unsigned)pair[1]<<8;
    q=(word>>shift)&127;
   }else q=row[2+off];
   if(!q&&(!fill||line!=rim))continue;
   uint16_t *dest=fb+(top+y)*W+left+x;
   if(fill==2&&line<rim)continue;
   if(!fill||line<rim||line>=base){*dest=pal[q];continue;}
   int half=rim+(base-rim)/2;
   if(fill==1&&line>=half){
    *dest=(line==half)?(uint16_t)(((pal[q]>>1)&0x7bef)+0x7b8b):pal[q];
    continue;
   }
   int edge=min2(x-l0,l1-1-x);
   if(edge==0||line==rim||line==base-1){*dest=rgb(0xffe4bd);continue;}
   unsigned glass=(edge<=2||x-l0==5||x-l0==6||l1-x==5)?0x91b4c9:0x383844;
   uint16_t k=rgb(glass);
   *dest=(uint16_t)(((*dest>>1)&0x7bef)+((k>>1)&0x7bef));

  }
 }
}
static void wood(int bottom){
 // Warm paired pools of light over narrow walnut boards.
 static bool ready;
#ifdef ESP_PLATFORM
 static uint16_t (*timber)[240];
 if(!timber)timber=heap_caps_malloc(97*480,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);
 if(!timber){rect(0,bottom-97,480,95,0x482320);return;}
#else
 static uint16_t timber[97][240];
#endif
 if(!ready){
  for(int y=0;y<97;y++)for(int x=0;x<240;x++){
   int z=x%41,dist=abs(x-120),grain=((x*97+(y/14+x*11)%3)*31%13);
   int t=(z<2?-23:z<5?9:z==22?-9:0)+grain-7;
   int glow=max2(0,119-dist)*max2(0,94-y)/135;
   int edge=max2(0,13-y)*3+max2(0,y-65);
   int r=68+t+glow-edge,g=30+t/2+glow*57/100-edge/2,b=29+t/3+glow/5-edge/3;
   if(y>=77){r+=(y-77)*5;g+=(y-77)*2;}
   unsigned col=max2(12,r)*65536+max2(7,g)*256+max2(9,b);
   if(y>=85)col=y<87?0xaa552e:y<89?0xee9b50:y<91?0x87401f:y<94?0x61281b:y==94?0x3e1b17:0x1f0d13;
   else if(y<2&&dist<20)col=0xffdda0;
   else if(y<6&&dist<23)col=0xae7336;
   timber[y][x]=rgb(col);
  }ready=true;
 }
 for(int y=max2(0,bottom-97);y<min2(W,bottom);y++){
  int n=y+97-bottom;
  for(int x=0;x<2;x++)memcpy(&fb[y*W+x*240],timber[n],480);
 }
}
static void drawShelf(void){
 int base=291+a.top;
 for(int r=max2(0,a.top/97-2);r<=a.top/97+3;r++){
  int y=base-97*r;
  if(y<1||y>576)continue;
  wood(y);
  for(int j=0;j<8;j++){
   int i=r*8+j;if(i<save.total)vessel(save.ids[i],30+j*60,y-9,79);
  }
 }
 if(a.top<189){
  picture(RACK,240,480+a.top,189);picture(CAT+(a.t/17%3==2),224,468+a.top,180);
  int drink=10;for(int k=save.total-1;k>=0;k--)if(drinks[save.ids[k]].cup<0){drink=save.ids[k];break;}
  vessel(drink,362,472+a.top,84);
  if((save.total||full())&&a.top<108){
   char total[30];snprintf(total,sizeof total,"%d / %d",save.total,LIMIT);
   rect(14,371+a.top,116,66,0x201216);mid(14,377+a.top,116,15,GOLD,total);
   btn(14,397+a.top,116,40,"清空酒柜",false);
  }
 }
 if(!save.total&&a.top==0){rect(71,120,338,44,0x281922);mid(73,132,334,18,GOLD,"选「今天喝这个」，摆上第一杯");}
}
static void star(int x,int y,unsigned c){
 rect(x-2,y-7,4,14,c);rect(x-7,y-2,14,4,c);rect(x-4,y-4,8,8,c);
}
static void modalBox(const char *s){
 bar(0,welcome[save.city],"手记",false);
 for(int i=0;i<W*W;i++)fb[i]=(fb[i]>>1)&0x7bef;
 rect(23,24,434,432,0xc47c42);rect(26,27,428,426,0x241821);
 mid(38,42,360,24,GOLD,s);btn(398,36,44,40,"X",false);
}
static void faceExtras(int j){
 int t=a.t%10;
 if(j==0||j==9){for(int x=0;x<2;x++)for(int i=0;i<3;i++)rect(182+x*93+i*6,182-i%2*3,3,8,0xf39482);}
 if(j==7||j==3||j==6){for(int i=0;i<3;i++)star(146+92*i,69+(i==1?-18:6)+t,0xffce63);}
 if(j==4)text(330,105-t,110,25,GOLD,"阿嚏！",1);
 if(j==5)text(335,101-t,120,22,GOLD,"z Z",1);
 if(j==8||j==1)star(349,131-t,0xff9e92);
 if(j==2)text(345,96+t,80,28,GOLD,"!!",1);
 if(j==10||j==11)star(137,157+t,GOLD);
}


static void goldCup(void){
 // 3-pixel enamel, bronze and gold tiles. The base carries the milestone.
 static const char *artwork[]={
 "   ###################   ",
 "   #WLLWWWWLLLWWLLYBO#   ",
 "  ##OLYYYBBBBBOOOORR##  ",
 " #YL#WLLYYYYYYYBBBO#LY# ",
 "#LB##WLLLYYYYYYYBBO##OL#",
 "#Y# #WLYYRYYYRYYBBO# #B#",
 "#Y# #LLYRRRRRRRYBBO# #B#",
 "#LB #YLBRLRRRLRBBBO# YB#",
 " #LO#LYYRRRRRRRYBOO#LB# ",
 "  #OL#LYYRRRRRYBBO#LO#  ",
 "   #BB#LYYYYYYBBO#BO#   ",
 "    ###OLLYYYBBOO###    ",
 "       #OLLYBBO#        ",
 "        ##YLO##         ",
 "         #LYB#          ",
 "        #LWYBO#         ",
 "         #LYO#          ",
 "        #LYYYO#         ",
 "      ##WLLYYBO##       ",
 "    ##WLWLLYYBBOO##     ",
 "   #OOOOBBBBBBOOOOR#    "
 };
 static const unsigned ink[]={0x391523,0xfffadd,0xffea86,0xffbf32,0xdb6b12,0x974118,0x6c241b};
 rect(44,295,91,6,0x421713);
 for(unsigned row=0;row<sizeof artwork/sizeof *artwork;row++){
  const char *keys="#WLYBOR";
  for(int col=0;artwork[row][col];col++){
   const char *q=strchr(keys,artwork[row][col]);
   if(q)rect(54+col*3,218+(int)row*3,3,3,ink[q-keys]);
  }
 }
 rect(59,279,63,18,0x441b19);rect(62,280,57,15,0x8a3819);
 mid(59,280,63,14,0xffeb9b,"1000");
 rect(54,295,72,3,0xffc44a);
 if((a.t/3)%4<2)star(51,212,0xffeea0);
 if((a.t/3)%4==2)star(133,239,0xfffcda);
}

static void battery_badge(int x,int y){
 unsigned ink=battery.charging?0x84e3bf:battery.percent<=TN_WARN?0xff8975:GOLD;
 char level[12];snprintf(level,sizeof level,"%d%%",battery.percent);
 rect(x,y,59,26,BG);
 rect(x+5,y+7,17,12,ink);rect(x+7,y+9,13,8,BG);rect(x+22,y+10,2,6,ink);
 rect(x+8,y+10,max2(2,battery.percent*11/100),6,ink);
 mid(x+25,y+6,32,14,ink,level);
}
static void render_scene(void){
 a.window_light=-1; // Only check for lighting changes while the window is visible.
 char buf[132];rect(0,0,480,480,BG);
 switch(a.page){
 case HOME:case GUIDE:{
  bool hint=a.page==HOME&&a.t<hint_until&&!a.phase&&battery.valid&&!battery.charging;
  bar(hint?4:a.pose,hint?"喵，我有点困了，给我充会儿电吧。":a.line,a.phase?"跳过":a.undo>a.t?"撤销":"手记",a.phase==1||a.phase==2||(a.phase==3&&a.tasting));
  if((save.seen&GOLD_CUP)&&!a.phase)goldCup();
  if(!a.phase){
   btn(13,9,86,38,cities[save.city],false);snprintf(buf,sizeof buf,"快乐 %d",save.heart);
   btn(174,10,132,36,buf,false);btn(365,9,102,38,"今日闲聊",false);
   if(battery.valid&&battery.percent<=TN_BADGE)battery_badge(107,15);
  }
  buttons("玩游戏","来一杯","对话");
  if(a.page==GUIDE){
   rect(36,104,408,179,WARM);rect(39,107,402,173,BG);
   mid(40,127,400,24,GOLD,"右滑看酒柜    左滑翻酒单");
   mid(40,175,400,19,0xffe7c1,"反向滑回吧台，酒卡左右翻页");
   mid(40,211,400,19,WARM,"下滑返回    ·    轻触开始");
  }
  break;}
 case INDEX:
  title("","随手翻翻");btn(24,8,136,41,"回吧台",false);
  snprintf(buf,sizeof buf,"%d 款",NUM);mid(160,18,160,20,GOLD,buf);
  rect(10,70,460,346,PAPER);rect(236,70,8,346,0xcda471);
  for(int c=0;c<14;c++){
   int x=c<7?20:250,y=76+c%7*48,n=0,first=-1;
   for(int j=0;j<NUM;j++)if(drinks[j].category==c){if(n==0)first=j;n++;}
   vessel(first,x+19,y+44,43);text(x+40,y+12,99,19,INK,cats[c],1);
   for(int j=46+span(cats[c],19);j<164;j+=5)rect(x+j,y+24,2,2,c==0||c==6?ROSE:0xc18341);
   snprintf(buf,sizeof buf,"%d",n);mid(x+162,y+13,44,17,RUST,buf);
  }
  btn(16,422,219,48,"查全部酒款",false);btn(244,422,220,48,"拼音首字母",false);break;
 case LIST:{
  snprintf(buf,sizeof buf,"%s   %d / %d",a.cat<0?"全部":cats[a.cat],a.n?a.first+1:0,a.n);title(buf,"搜索");
  for(int j=0;j<6&&a.first+j<a.n;j++){
   int i=a.rows[a.first+j],y=59+j*62;
   rect(12,y,456,61,j%2?0xf8e5c1:PAPER);vessel(i,45,y+59,57);
   text(79,y+8,333,span(drinks[i].name,19)>330?16:19,INK,drinks[i].name,1);text(79,y+32,365,15,RUST,drinks[i].en,1);
   if(count(i)){snprintf(buf,sizeof buf,"%d次",count(i));mid(405,y+6,57,15,RUST,buf);}
  }
  if(!a.n)mid(0,203,480,18,GOLD,"没有找到，换几个首字母试试。");
  btn(25,431,133,40,"上一页",false);btn(166,431,148,40,"目录",false);btn(322,431,133,40,"下一页",false);break;}
 case CARD:case DETAIL:{
  int i=a.page==CARD?a.rows[a.index]:save.ids[a.detail];const struct Drink *d=&drinks[i];
  if(a.page==DETAIL)snprintf(buf,sizeof buf,"第 %d 瓶 · 记录",a.detail+1);
  else snprintf(buf,sizeof buf,"%s %d/%d",cats[d->category],a.index+1,a.n);
  rect(0,0,480,57,0x281922);mid(18,19,179,20,GOLD,buf);
  btn(202,8,124,41,a.page==DETAIL||a.origin==DETAIL?"回酒柜":"目录",false);btn(334,8,121,41,"回吧台",false);
  rect(10,68,460,344,PAPER);rect(234,68,8,344,0xceaa78);
  vessel(i,121,252,175);mid(15,264,214,22,INK,d->name);
  text(30,300,190,15,RUST,d->en,3);snprintf(buf,sizeof buf,"我记过 %d 次",count(i));mid(14,376,218,17,RUST,buf);
  text(255,88,190,18,RUST,d->cup<0?"配方":"产地与类型",1);
  text(255,117,192,16,INK,d->info,5);
  text(255,232,190,18,RUST,d->cup<0?"调法":"风味",1);
  text(255,263,190,16,INK,d->cup<0?d->method:d->flavor,5);
  snprintf(buf,sizeof buf,"阿墨尝过 %d 次",save.tastes[i]);mid(248,376,207,17,RUST,buf);
  if(a.page==CARD){
   mid(0,440,46,24,GOLD,"<");btn(49,419,172,52,"摆上吧台",false);btn(227,419,201,52,full()?"已满 · 清空酒柜":"今天喝这个",true);mid(432,440,46,24,GOLD,">");
  }else{if(save.place[a.detail]>0&&save.place[a.detail]<=SCENE_COUNT){
     snprintf(buf,sizeof buf,"%s窗景",cities[save.place[a.detail]-1]);mid(14,350,218,15,RUST,buf);}
    btn(21,416,133,46,"看酒卡",false);btn(161,416,158,46,"移除这次",false);btn(326,416,132,46,"回吧台",true);}
  break;}

 case SHELF:drawShelf();break;
 case CLEAR_RACK:
  drawShelf();
  rect(40,119,400,231,0xc7803b);rect(43,122,394,225,0x281922);
  mid(45,143,390,23,GOLD,full()?"本轮已满，清空后才能新增":"清空酒柜？");
  snprintf(buf,sizeof buf,"这 %d 条酒柜记录将永久删除。",save.total);
  mid(46,191,388,18,0xffe8c2,buf);
  mid(46,222,388,16,WARM,(save.seen&GOLD_CUP)?"保留纪念金杯、手记和游戏进度":"保留手记和游戏进度");
  btn(60,270,170,52,"保留",true);btn(250,270,170,52,"确认清空",false);break;
 case REMOVE:
  drawShelf();
  rect(43,129,394,215,0xc7803b);rect(46,132,388,209,0x281922);
  mid(57,154,366,23,GOLD,"从酒柜移除这一次？");
  snprintf(buf,sizeof buf,"第 %d 瓶  ·  %s",a.detail+1,drinks[save.ids[a.detail]].name);
  mid(55,205,370,19,0xffe4b8,buf);
  btn(61,261,168,56,"保留",false);btn(249,261,168,56,"确认移除",true);break;
 case CITIES:
  snprintf(buf,sizeof buf,"窗外 · %s",cities[save.city]);modalBox(buf);
  for(int k=0;k<SCENE_COUNT;k++){
   int i=cityOrder[k];bool selected=!save.follow&&save.city==i;
   btn(41+k%4*101,86+k/4*47,95,42,cities[i],selected);
  }
  btn(243,321,196,42,"随饮品切换",save.follow);
  btn(41,375,398,56,"按当前位置选最近场景",true);
  break;
 case LOCATE:
  if(locating()){
   modalBox("正在定位");
   picture(CAT+1,240,245,146);
   mid(38,266,404,20,GOLD,a.locating==LOC_SEARCH?"正在连接 Wi-Fi":a.locating==LOC_CLOCK?"正在校准网络时间":"正在估算网络位置");
   mid(38,305,404,17,0xf7c590,"定位成功后，自动锁定最近的窗景。");
   btn(41,375,398,56,"取消，返回手选",false);
   break;
  }
  modalBox("手动选择所在城市");
  if(a.locating==LOC_CONFIG)snprintf(buf,sizeof buf,"扫到 %d 个热点，请在 Vibe 配网",scene_network_count());
  mid(33,84,414,16,0xf7c590,battery.eco?"电量低，请手选城市":a.locating==LOC_CONFIG?buf:a.locating==LOC_OFFLINE?"未连上 Wi-Fi，请手选或重试":"网络定位不可用，请手选或重试");
  if(a.cleaned)mid(30,438,420,13,GOLD,a.cleaned>0?"测试记录已清空":"清理未完成");
  for(int j=0;j<18;j++)btn(41+j%3*135,114+j/3*44,128,40,nearby[j+a.location*18].name,false);
  btn(41,386,127,47,a.location?"上一页":"更多城市",false);btn(176,386,127,47,"经纬度",false);btn(311,386,127,47,"重新定位",true);break;
 case GEO:
  modalBox("按坐标匹配");
  mid(40,86,400,16,0xffe5bb,"纬度在前，经度在后。只在本机计算");
  for(int i=0;i<2;i++){
   snprintf(buf,sizeof buf,"%s %s",i?"经度":"纬度",a.coords[i]);
   btn(41+i*203,117,195,47,buf,a.coord==i);
  }
  for(int j=0;j<12;j++){
   buf[0]="123456789.0-"[j];buf[1]=0;
   btn(42+j%3*135,176+j/3*49,127,45,buf,false);
  }
  btn(42,383,128,49,"退格",false);btn(177,383,261,49,a.invalid?"坐标有误，请重试":"匹配最近场景",true);break;
 case ALBUM:
  modalBox("表情册");
  mid(36,83,406,16,0xfac487,"点一下试演，星星代表已经遇见");
  for(int n=0;n<12;n++){
   int x=41+n%3*135,y=112+n/3*63;
   btn(x,y,128,57,faceName[n],false);
   if(save.seen&(1<<n))star(x+12,y+11,0xffcc65);
  }
  btn(42,377,397,55,"回到吧台时光",true);break;
 case ACT:case REACT:
  bar(facePose[a.album],a.line,"收起",false);faceExtras(a.album);
  if(a.page==ACT)choices("下个表情","表情册","回吧台");
  else choices(a.album==0||a.album==7?"递杯水":a.album==4?"递纸巾":a.album==2?"递方糖":"碰个爪","接个话","记一笔");
  break;
 case HEART:
  modalBox("阿墨的心情");
  snprintf(buf,sizeof buf,"快乐    %d / 100",save.heart);mid(30,115,420,22,GOLD,buf);
  rect(61,163,358,18,0x553432);rect(62,164,356*save.heart/100,16,0xff9077);
  mid(44,212,390,20,GOLD,a.warm>a.t?"微醺  ·  脸颊发热":"微醺  ·  清醒");
  mid(37,263,406,16,0xffe2b7,"摸摸头、聊天和玩游戏都会带来好心情。");
  btn(41,319,194,49,"表情册",false);btn(244,319,194,49,"闲聊日记",false);btn(41,381,397,48,"知道了",true);break;
 case DIARY:
  title("闲聊日记","回吧台");
  if(!save.chatCount)mid(0,184,480,19,GOLD,"和阿墨聊几句，再来翻翻。");
  for(int j=0;j<4&&j+a.first<save.chatCount;j++){
   int v=save.chat[(save.chatHead+31-a.first-j)%32];
   if(v/2>=NSTORY)continue;
   rect(16,69+j*98,448,92,0x37232a);text(26,79+j*98,425,16,GOLD,stories[v/2][0],2);
   text(26,120+j*98,425,15,0xffe7c1,stories[v/2][v%2?4:2],2);
  }break;
 case GAME:{
  modalBox("一起玩");
  const char *games[]={"猜杯中物","翻牌配对","表情册","每日闲聊","闲聊日记","换个城市"};
  for(int j=0;j<6;j++)btn(41+j%2*203,100+j/2*66,196,58,games[j],false);
  snprintf(buf,sizeof buf,"默契星  %d / %d",save.wins,NQUIZ);mid(33,307,414,18,GOLD,buf);
  if(save.best)snprintf(buf,sizeof buf,"翻牌最佳  %d 步",save.best);
  else strcpy(buf,"翻牌最佳  —");
  mid(33,337,414,17,GOLD,buf);btn(41,380,398,50,"玩法说明",true);break;}
 case CHOOSE:{
  const char *wants[]={"海风与烟熏","果甜与木香","酸甜清爽","微苦夜色","无酒精","随你挑吧"};
  const char *sub[]={"泥煤 · 海盐","蜂蜜 · 果干","青柠 · 气泡","咖啡 · 草本","柚子气泡水","全酒单随机"};
  title("来一杯","看酒单");mid(12,74,456,23,GOLD,"想让我挑什么味道？");
  for(int k=0;k<6;k++){
   int x=18+k%2*226,y=116+k/2*93;
   btn(x,y,218,86,"",false);mid(x,y+14,218,22,0xffe5af,wants[k]);mid(x,y+49,218,17,0xe9ac73,sub[k]);
  }
  btn(23,405,434,54,"查全部酒款",true);break;}
 case NOTES:{
  title("阿墨的手记","回吧台");
  int n=0;for(int i=0;i<NUM;i++)if(save.tastes[i]){
   if(n>=a.first&&n<a.first+6){int y=66+(n-a.first)*63;vessel(i,46,y+56,53);snprintf(buf,sizeof buf,"%s    %d 次",drinks[i].name,save.tastes[i]);mid(84,y+16,371,18,GOLD,buf);}n++;
  }
  if(!n)mid(0,170,480,19,GOLD,"摆上吧台，阿墨就会写下第一篇手记。");
  a.n=n;break;}

 case SEARCH:{
  title("首字母 / 英文 / 数字","查看结果");
  mid(0,74,480,22,GOLD,a.query[0]?a.query:"如 BF389 找奔富 389");
  for(int k=0;k<36;k++){buf[0]="ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789"[k];buf[1]=0;btn(12+k%6*76,113+k/6*50,71,46,buf,false);}
  btn(13,420,215,48,"退格",false);btn(234,420,228,48,"查看结果",true);break;}
 case QUIZ:case SCORE:{
  const struct Q *q=&questions[a.q];
  if(a.page==QUIZ){
   bar(0,q->prompt,"返回",true);if(q->visual)vessel(q->a,396,299,140);
   choices(drinks[a.options[0]].name,drinks[a.options[1]].name,drinks[a.options[2]].name);
  }else{
   snprintf(buf,sizeof buf,"%s%s！默契星 %d / %d",a.pick==a.right?"猜对了，":"答案是",drinks[q->a].name,save.wins,NQUIZ);
   bar(a.pick==a.right?6:5,buf,"返回",true);vessel(q->a,398,299,121);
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
   if(up)vessel(a.match[j],x+52,y+107,97);else mid(x,y+41,105,27,GOLD,"?");
  }
  if(a.matched==4095)btn(83,206,314,64,"配对成功！再玩一局",true);
  break;
 }
}

static void render(void){
 if(battery.saying_goodnight){
  rect(0,0,W,W,0x100d17);
  picture(CAT+4,240,259,174);
  mid(30,294,420,22,GOLD,"今晚就陪你到这里啦。");
  mid(30,333,420,18,0xffeed9,"等我睡醒，我们再见。");
  char note[64];snprintf(note,sizeof note,"电量 %d%%  ·  正在关机",battery.percent);
  mid(30,402,420,16,ROSE,note);
  return;
 }
 render_scene();
 // Reduce OLED light output without altering the panel's saved brightness.
 if(battery.eco)for(int k=0;k<W*W;k++)fb[k]=(fb[k]>>1)&0x7bef;
}

static void talk(void){a.page=TALK;a.story=save.story++%NSTORY;a.answer=0;store();}
static void recommend(int k){
 const char *keys[]={"烟熏","果","气泡","苦",""};
 if(k>=5){card(rng(NUM),CHOOSE);return;}
 int n=0,chosen=-1;
 for(int i=0;i<NUM;i++){
  const struct Drink *d=&drinks[i];
  if(k==0&&d->category!=1)continue;
  if(k==4&&d->category!=6)continue;
  if((strstr(d->flavor,keys[k])||(k==0&&strstr(d->flavor,"泥煤"))||(k==1&&strstr(d->flavor,"蜂蜜"))||
    (k==2&&strstr(d->flavor,"酸"))||(k==3&&strstr(d->flavor,"草本")))&&rng(++n)==0)chosen=i;
 }
 card(chosen<0?0:chosen,CHOOSE);
}
static void back(void){
 switch(a.page){
 case GUIDE:store();home();break;
 case LIST:a.page=INDEX;break;
 case SEARCH:list(a.cat);break;
 case CARD:a.page=a.origin;break;
 case DETAIL:a.page=SHELF;break;
 case REMOVE:a.page=DETAIL;break;
 case GEO:a.page=LOCATE;break;
 case LOCATE:a.locating=LOC_IDLE;a.page=CITIES;break;
 case PAIR:case QUIZ:case SCORE:case ALBUM:a.page=GAME;break;
 default:home();break;
 }
}
static void touch(int x,int y,int dx,int dy){
 if(battery.saying_goodnight)return;
 hint_until=0;
 if(a.page==GUIDE){back();return;}
 if(a.page==CLEAR_RACK){
  if(abs(dx)>14||abs(dy)>14){a.page=a.confirmFrom;return;}
  if(y>=270&&y<322&&x>=250&&x<420)clear_cabinet();
  else if(x<231||y<119||y>350)a.page=a.confirmFrom;
  return;
 }
 if(a.page==REMOVE&&(abs(dx)>45||abs(dy)>38)){a.page=DETAIL;return;}
 if(a.page==ACT&&abs(dx)>45){select_face((a.album+(dx<0?1:11))%12);return;}
 if((a.page==CARD||a.page==DETAIL||a.page==NOTES)&&dy>95&&abs(dy)>abs(dx)){home();return;}
 if(a.phase){done();return;}
 if(abs(dx)>45&&abs(dx)>abs(dy)){
  if(a.page==HOME){if(dx<0)a.page=INDEX;else cabinet();}
  else if(a.page==CARD&&a.n)a.index=(a.index+(dx<0?1:a.n-1))%a.n;
  else if(a.page==SHELF||a.page==DETAIL)home();else if(dx>0)back();
  return;
 }
 if(abs(dy)>38){
  if(a.page==LIST||a.page==NOTES)a.first=max2(0,min2(max2(0,(a.n-1)/6*6),a.first+(dy<0?6:-6)));
  else if(a.page==DIARY)a.first=max2(0,min2(max2(0,(save.chatCount-1)/4*4),a.first+(dy<0?4:-4)));
  else if(a.page==SHELF)a.top=shelfScroll(a.top,dy);
  else if(dy>0)back();
  return;
 }
 int choice=min2(2,x/160);
 switch(a.page){
 case HOME:
  if(y<58){if(x<124)a.page=CITIES;else if(x>337)talk();else a.page=HEART;}
  else if(y>392){if(x<134)a.page=GAME;else if(x>346)talk();else a.page=CHOOSE;}
  else if(y>320&&x>370){
   if(a.undo>a.t&&save.total){save.total--;save.place[save.total]=0;save.ids[save.total]=0;if(a.award){save.seen&=~GOLD_CUP;a.award=0;}a.companion=0;a.undo=0;say("已撤销，杯子还放在你手边。",1,15);store();}
   else{a.first=0;a.page=NOTES;}
  }else if((save.seen&GOLD_CUP)&&x>=34&&x<=147&&y>=198&&y<=316)say("这是我们第一千条回忆的纪念金杯。",7,25);
  else if(x>338&&a.cur>=0)card(a.cur,HOME);
  else{save.heart=min2(100,save.heart+1);int v=rng(12);save.seen|=1u<<v;store();say(faceLine[v],facePose[v],12);}
  break;
 case INDEX:
  a.query[0]=0;
  if(y<60){if(x>305)card(rng(NUM),INDEX);else if(x<175)home();}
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
  if(y<60){if(x>=340)home();else if(x>=199)a.page=a.origin==DETAIL?SHELF:INDEX;else back();}
  else if(y>=415){if(x<49||x>428)a.index=(a.index+(x<49?a.n-1:1))%a.n;else order(x<224);}
  break;
 case SHELF:{
  int foot=291+a.top;
  if(x>=14&&x<130&&y>=371+a.top&&y<438+a.top&&(save.total||full())){confirm_clear();break;}
  if(y>=foot){home();break;}
  int j=(foot-y-1)/97*8+x/60;if(j>=0&&j<save.total){a.detail=j;a.page=DETAIL;}
  break;}
 case DETAIL:
  if(y<60){if(x>=340)home();else a.page=SHELF;}
  else if(y>=412){
   if(choice==0)card(save.ids[a.detail],DETAIL);
   else if(choice==1)a.page=REMOVE;
   else home();
  }break;
 case REMOVE:
  if(y>=255&&y<=323&&x>=248&&x<=425)remove_entry();else a.page=DETAIL;
  break;
 case CITIES:
  if(y<85){home();break;}
  if(x<41||x>=439)break;
  if(y>=375&&y<431){start_location();break;}
  if(x>=243&&y>=321&&y<363){
   save.follow=1;if(a.cur>=0)save.city=drink_city(a.cur);store();home();say("下一杯，让窗外跟着香气旅行。",1,15);
  }else if(y>=86&&y<363&&(x-41)%101<95&&(y-86)%47<42){
   int k=(y-86)/47*4+(x-41)/101;
   if(k<SCENE_COUNT)follow_scene(cityOrder[k]);
  }break;
 case LOCATE:
  if(y<85){back();break;}
  if(locating()){
   if(y>=375&&y<431&&x>=41&&x<439)back();
   break;
  }
  if(y>=380){
   if(x<171)a.location=!a.location;
   else if(x>=307)start_location();
   else{a.page=GEO;a.invalid=a.coord=0;memset(a.coords,0,sizeof a.coords);}
  }else if(y>=114&&y<378&&x>=41&&x<439){
   int n=a.location*18+(y-114)/44*3+(x-41)/135;const Place *p=&nearby[n];
   follow_scene(nearest_scene(p->lat,p->lon));
   char line[110];snprintf(line,sizeof line,"离%s最近的窗景是%s。",p->name,cities[save.city]);say(line,1,17);
  }break;
 case GEO:{
  if(y<85){a.page=LOCATE;break;}
  a.invalid=0;
  if(y>=117&&y<170){a.coord=x>=240;break;}
  char *s=a.coords[a.coord];int n=strlen(s);
  if(y>=176&&y<372&&x>=42&&x<=439){
   char ch="123456789.0-"[(y-176)/49*3+(x-42)/135];
   if(n<9&&!(ch=='-'&&n)&&!(ch=='.'&&strchr(s,'.'))){s[n]=ch;s[n+1]=0;}
  }else if(y>=380&&x<174){if(n)s[n-1]=0;}
  else if(y>=380){
   char *end;double lat=strtod(a.coords[0],&end);if(!*a.coords[0]||*end||fabs(lat)>90)a.invalid=1;
   double lon=strtod(a.coords[1],&end);if(!*a.coords[1]||*end||fabs(lon)>180)a.invalid=1;
   if(!a.invalid){follow_scene(nearest_scene((int)round(lat*100),(int)round(lon*100)));memset(a.coords,0,sizeof a.coords);}
  }break;}
 case HEART:
  if(y>=311&&y<371){a.first=0;a.page=x<240?ALBUM:DIARY;}else if(y>=378||y<86)home();
  break;
 case DIARY:if(y<60)home();break;
 case ALBUM:
  if(y<85)home();
  else if(y>=372)a.page=GAME;
  else if(y>=112&&y<364&&x>=41&&x<439)select_face((y-112)/63*3+(x-41)/135);
  break;
 case ACT:
  if(y>390&&choice==0)select_face((a.album+1)%12);
  else if(y>390&&choice==1)a.page=ALBUM;else home();
  break;
 case REACT:
  if(y<390){if(y>=320&&x>365)home();break;}
  if(choice==2){a.first=0;a.page=NOTES;}
  else{
   int k=a.album;home();save.heart=min2(100,save.heart+1);store();
   if(choice==1)say(k==7?"没有转，我只是在找北。":"你也闻到了吗？我把这阵香气留下来。",1,19);
   else if(k==0||k==7){a.warm=0;say("靠着你的袖子，让我打个小盹……",4,22);}
   else say(k==4?"谢谢！咦，纸巾上有三个爪印。":k==2?"谢谢。下次我离那颗柠檬远一点。":"啪！碰个爪，掌心的小星星送你。",2,19);
  }break;
 case GAME:
  if(y<85){home();break;}
  if(y>=377){a.page=GUIDE;break;}
  if(y>=100&&y<298){
   int v=(y-100)/66*2+x/240;
   switch(v){case 0:quiz();break;case 1:pairs();break;case 2:a.page=ALBUM;break;case 3:talk();break;case 4:a.first=0;a.page=DIARY;break;case 5:a.page=CITIES;break;}
  }break;
 case CHOOSE:
  if(y<65){if(x>300)a.page=INDEX;else home();}
  else if(y>=400){a.query[0]=0;list(-1);}
  else if(y>=116&&y<395)recommend((y-116)/93*2+x/240);
  break;
 case NOTES:
  if(y<64)home();
  else{int n=a.first+(y-64)/63;for(int i=0;i<NUM;i++)if(save.tastes[i]&&!n--){card(i,HOME);break;}}
  break;

 case QUIZ:case SCORE:case TALK:
  if(y<392){if(y>=320&&x>366)home();break;}
  if(a.page==QUIZ){
   a.pick=choice;a.page=SCORE;save.step=(save.step+1)%NQUIZ;
   int mask=1<<(a.q%8);
   if(choice==a.right&&!(save.won[a.q/8]&mask)){save.won[a.q/8]|=mask;save.wins++;save.heart=min2(save.heart+3,100);}
   store();
  }else if(a.page==SCORE){if(choice==0)quiz();else if(choice==1)card(questions[a.q].a,SCORE);else home();}
  else if(choice==2)home();else if(!a.answer){a.answer=choice?4:2;save.chat[save.chatHead]=a.story*2+!!choice;
   save.chatHead=(save.chatHead+1)%32;if(save.chatCount<32)save.chatCount++;save.heart=min2(100,save.heart+1);store();}else if(choice==0)talk();else a.page=CHOOSE;
  break;
 case PAIR:{
  if(y<64){home();break;}if(a.matched==4095){pairs();break;}
  int j=max2(0,(x-15)/114)+max2(0,(y-73)/124)*4;
  if(j>=12||a.freeze||j==a.a||(a.matched&(1<<j)))break;
  if(a.a<0)a.a=j;
  else{a.moves++;a.b=j;if(a.match[a.a]==a.match[j]){a.matched|=(1<<j)|(1<<a.a);a.a=a.b=-1;
    if(a.matched==4095&&(!save.best||a.moves<save.best)){save.best=a.moves;store();}}else a.freeze=a.t+4;}
  break;}
 }
}
static bool tick_state(void){
 a.t++;
 // Only accept results for the active scan. A cancelled or expired request may
 // still finish in the Wi-Fi worker, but must never replace a manual choice.
 if(a.page==LOCATE&&locating()&&!a.down){
  int lat=0,lon=0;LocationStatus status=scene_scan_poll(&lat,&lon);
  if(status==LOC_IDLE||drink_clock_ms()-a.scan_started_ms>=LOC_TIMEOUT_MS)status=LOC_ERROR;
  if(status==LOC_OK){
   a.locating=LOC_OK;
   follow_scene(nearest_scene(lat,lon));char m[100];
   snprintf(m,sizeof m,a.cleaned>0?"测试记录已清空，已锁定%s窗景。":"根据网络位置，已锁定%s窗景。",cities[save.city]);
   say(m,1,a.cleaned?150:26);return true;
  }
  if(a.locating!=status){a.locating=status;return true;}
 }
 if(a.page==PAIR&&a.freeze&&a.t>=a.freeze){a.freeze=0;a.a=a.b=-1;return true;}
 if(a.page==SHELF)return !battery.eco&&a.t%17==0;
 if(a.page==ACT||a.page==REACT)return !battery.eco&&a.t%2==0;
 if(a.page!=HOME)return false;
 if(a.phase){
  int dt=a.t-a.started;
  if(dt>=12)done();
  else if(dt==4){a.phase=2;a.pose=drinks[a.cur].pour;}
  else if(dt==8){a.phase=3;a.pose=a.tasting?14:20;say(a.tasting?"让我先尝一小口。":"好啦，放在你手边。",a.pose,0);}
  else return false;
  return true;
 }
 int l=drink_level(drink_clock_ms()-a.served_ms);
 bool changed=a.level!=l;
 a.level=l;
 if(a.companion&&a.cur>=0&&l>a.lastStage&&(!a.until||a.t>=a.until)){
  company(l);return true;
 }
 if(changed)return true;
 if(a.until&&a.t>=a.until){say(welcome[save.city],0,0);return true;}
 if(!battery.eco&&a.t%51==0&&!a.until){a.pose=rng(2)?1:8;a.until=a.t+8;return true;}
 return a.t==a.undo||(!battery.eco&&(save.seen&GOLD_CUP)&&a.t%3==0);
}
static bool tick(void){
 bool refresh=false;
#ifdef ESP_PLATFORM
 refresh=power_board_poll();
 if(refresh)scene_save_power(battery.eco);
#endif
 if(battery.saying_goodnight){a.down=0;return refresh;}
 if(battery.eco&&a.page==LOCATE&&locating()){a.locating=LOC_OFFLINE;refresh=true;}
 if(battery.valid&&battery.percent>TN_WARN+2)warned=false;
 if(battery.valid&&!battery.charging&&battery.percent<=TN_WARN&&!warned&&a.page==HOME&&!a.phase){
  warned=true;hint_until=a.t+36;refresh=true;
 }
 return tick_state()||refresh||a.t==hint_until||
        (a.window_light>=0&&a.t%5==0&&a.window_light!=scene_light(save.city));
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
 if(battery.saying_goodnight)return;
 if(pressed){
  if(!a.down){a.sx=x;a.sy=y;a.down=1;a.dragTop=a.top;a.dragged=0;}
  a.x=x;a.y=y;
  if(shelfDrag(x,y))repaint(ctx);
 }
 else if(a.down){a.down=0;if(!a.dragged)touch(a.sx,a.sy,a.x-a.sx,a.y-a.sy);repaint(ctx);}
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
#ifdef ESP_PLATFORM
 scene_save_power(battery.eco);
#endif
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
