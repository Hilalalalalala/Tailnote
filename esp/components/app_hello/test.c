#define TEST_UI 1
#define TAILNOTE_TEST_LOCATION 1
#define TAILNOTE_TEST_TIME 1
#define TN_ASSET_PATH "pictures.bin"
#include "app_hello.c"
#include <assert.h>
static LocationStatus response;
static int test_lat,test_lon,starts;
int scene_network_count(void){return 3;}
void scene_scan_start(void){starts++;response=LOC_SEARCH;}
LocationStatus scene_scan_poll(int *lat,int *lon){
 if(response==LOC_OK){*lat=test_lat;*lon=test_lon;}
 return response;
}
static void shot(const char *file){render();FILE *f=fopen(file,"wb");assert(f);fwrite(fb,2,W*W,f);fclose(f);}
static void tap(int x,int y){touch(x,y,0,0);}
static void test_lighting(void){
 Saved before=save;unsigned char ui[sizeof a];memcpy(ui,&a,sizeof a);
 const time_t winter=1768435200,summer=1781481600; // UTC midnight, 15 Jan and 15 Jun 2026
 const int winter_offset[]={9,8,8,0,1,9,-5,8,8,8,8,8,8,8,8,8,8,8,8,8,0,8};
 const int period[]={0,0,0,0,0,1,1,1,1,2,2,2,2,2,2,2,3,3,3,0,0,0,0,0};
 assert(sizeof winter_offset/sizeof winter_offset[0]==SCENE_COUNT);
 for(int city=0;city<SCENE_COUNT;city++){
  test_utc=0;assert(scene_light(city)==0);
  for(int dst=0;dst<2;dst++)for(int h=0;h<24;h++){
   int offset=winter_offset[city]+(dst&&(city==3||city==4||city==6||city==20));
   test_utc=(dst?summer:winter)+3600*h;
   assert(scene_light(city)==period[(h+offset+24)%24]);
  }
 }
 // UTC instants at the four 2026 daylight-saving boundaries.
 const struct {time_t at;int city,from,to;} changes[]={
  {1772928000+7*3600,6,-5,-4},{1793491200+6*3600,6,-4,-5},
  {1774742400+3600,3,0,1},{1792886400+3600,3,1,0},
  {1774742400+3600,4,1,2},{1792886400+3600,4,2,1},
  {1774742400+3600,20,0,1},{1792886400+3600,20,1,0}
 };
 for(size_t i=0;i<sizeof changes/sizeof changes[0];i++){
  time_t t=changes[i].at-1;assert(scene_offset(changes[i].city,gmtime(&t))==changes[i].from);
  t++;assert(scene_offset(changes[i].city,gmtime(&t))==changes[i].to);
 }
 const int sample_hour[]={11,21,3,8};
 save.city=0;home();
 for(int mode=0;mode<4;mode++){
  test_utc=winter+sample_hour[mode]*3600;
  char file[32];snprintf(file,sizeof file,"city0light%d.raw",mode);shot(file);
  assert(a.window_light==mode);
 }
 // 04:59:59 -> 05:00 Tokyo. Repaint once without requiring a tap.
 test_utc=winter+20*3600-1;render();assert(a.window_light==0);
 test_utc++;a.t=4;assert(tick());render();assert(a.window_light==1);
 a.t=9;assert(!tick());
 test_utc=0;save=before;memcpy(&a,ui,sizeof a);
}
static void test_locations(void){
 Saved before=save;unsigned char ui[sizeof a];memcpy(ui,&a,sizeof a);
 tap(44,20);assert(a.page==CITIES);shot("city.raw");
 save.follow=1;tap(242,400);assert(a.page==LOCATE&&locating()&&starts==1);shot("locating.raw");
 // A touch where Dongguan would be in the fallback grid must not select it.
 tap(74,124);assert(a.page==LOCATE&&save.city==7&&save.follow);
 response=LOC_CLOCK;tick();assert(a.locating==LOC_CLOCK);tap(74,124);assert(a.page==LOCATE);
 response=LOC_REQUEST;tick();assert(a.locating==LOC_REQUEST);
 test_lat=2302;test_lon=11375;response=LOC_OK;tick();
 assert(a.page==HOME&&save.city==8&&!save.follow&&strstr(a.line,"广州"));shot("matched.raw");
 card(0,HOME);order(false);done();assert(save.city==8&&save.place[0]==9);
 // Neither cancellation nor a late reply after a timeout may change the scene.
 tap(44,20);tap(230,408);test_lat=2254;test_lon=11406;response=LOC_OK;
 a.down=1;tick();assert(a.page==LOCATE);a.down=0;tap(220,400);tick();
 assert(a.page==CITIES&&save.city==8&&!locating());
 tap(230,408);a.t+=LOC_TIMEOUT_MS/200;tick();assert(a.locating==LOC_ERROR);
 response=LOC_OK;tick();assert(a.page==LOCATE&&save.city==8&&a.locating==LOC_ERROR);
 tap(364,400);assert(starts==4&&locating());response=LOC_OK;tick();assert(a.page==HOME&&save.city==7);
 // Offline and unconfigured networks still allow the manual and coordinate paths.
 tap(44,20);tap(230,408);response=LOC_OFFLINE;tick();
 assert(a.page==LOCATE&&a.locating==LOC_OFFLINE);shot("offline.raw");
 tap(74,124);assert(a.page==HOME&&save.city==8);
 tap(44,20);tap(230,408);response=LOC_CONFIG;tick();assert(a.locating==LOC_CONFIG);render();
 tap(74,400);assert(a.location==1);tap(364,400);assert(a.locating==LOC_SEARCH&&!a.location);
 response=LOC_ERROR;tick();tap(220,400);assert(a.page==GEO);
 strcpy(a.coords[0],"22.54");strcpy(a.coords[1],"114.06");tap(345,400);assert(save.city==7&&a.page==HOME);
 // Each new city works in the picker, via automatic matching, and after a reload.
 int seen[SCENE_COUNT]={0};
 for(int k=0;k<SCENE_COUNT;k++){
  int id=cityOrder[k];assert(id>=0&&id<SCENE_COUNT&&!seen[id]++);
  const Place *p=&scene_coords[id];
  assert(!strcmp(p->name,cities[id])&&nearest_scene(p->lat,p->lon)==id);
  tap(44,20);tap(88+k%4*101,107+k/4*47);assert(a.page==HOME&&save.city==id&&!save.follow);
  if(id<ORIGINAL_SCENES)continue;
  char file[32];snprintf(file,sizeof file,"city%d.raw",id);shot(file);
  tap(44,20);tap(84,113);assert(save.city==7);
  tap(44,20);tap(230,408);test_lat=p->lat;test_lon=p->lon;response=LOC_OK;tick();
  assert(a.page==HOME&&save.city==id);
  card(0,HOME);order(false);done();assert(save.place[save.total-1]==id+1);
  Saved archive=save;save=before;assert(load_archive(&archive,sizeof archive));
  assert(save.city==id&&!save.follow&&save.place[0]==9&&save.place[save.total-1]==id+1);
 }
 Saved invalid=save;invalid.city=SCENE_COUNT;assert(!load_archive(&invalid,sizeof invalid));
 save=before;memcpy(&a,ui,sizeof a);
}
static void test_menu_navigation(void){
 Saved before=save;unsigned char ui[sizeof a];memcpy(ui,&a,sizeof a);
 assert(a.page==GUIDE);shot("guide.raw");tap(200,160);assert(a.page==HOME);
 touch(80,200,220,0);assert(a.page==SHELF);touch(380,200,-220,0);assert(a.page==HOME);
 touch(380,200,-220,0);assert(a.page==INDEX);
 tap(240,28);assert(a.page==INDEX);
 tap(90,28);assert(a.page==HOME);
 touch(380,200,-220,0);tap(390,28);assert(a.page==CARD&&a.origin==INDEX);
 tap(260,28);assert(a.page==INDEX);touch(80,200,220,0);assert(a.page==HOME);
 tap(69,427);tap(230,405);assert(a.page==GUIDE);tap(200,160);assert(a.page==HOME);
 assert(!memcmp(&before,&save,sizeof save));
 memcpy(&a,ui,sizeof a);
}
static void test_power(void){
 Saved before=save;unsigned char ui[sizeof a];memcpy(ui,&a,sizeof a);
 home();a.cur=96;
 PowerSample x={.percent=20,.mv=3650,.ma=-35,.discharging=true};
 power_feed(&battery,&x);tick();assert(!battery.eco&&!warned);shot("low20.raw");
 x.percent=10;power_feed(&battery,&x);tick();assert(warned&&hint_until>a.t);shot("low10.raw");
 x.percent=5;power_feed(&battery,&x);tick();assert(battery.eco);shot("low5.raw");
 int n=starts;start_location();assert(a.locating==LOC_OFFLINE&&starts==n);home();
 x.percent=3;for(int i=0;i<8;i++)power_feed(&battery,&x);
 assert(battery.low_count==0);
 x.percent=2;power_feed(&battery,&x);power_feed(&battery,&x);
 assert(!battery.saying_goodnight);
 power_feed(&battery,NULL);assert(!battery.valid&&!battery.low_count);
 for(int i=0;i<3;i++)power_feed(&battery,&x);
 assert(battery.saying_goodnight&&battery.low_count==3);shot("goodnight.raw");
 tap(222,441);assert(a.page==HOME);
 x.usb=true;power_feed(&battery,&x);assert(!battery.saying_goodnight&&battery.charging);
 x.usb=false;x.ma=18;power_feed(&battery,&x);assert(!battery.low_count&&battery.charging);
 x.ma=-50;x.percent=0;for(int i=0;i<4;i++)power_feed(&battery,&x);
 assert(battery.saying_goodnight&&battery.low_count==4);
 // Rebound after cutoff must not restart a full UI on 3-5%.
 battery=(PowerGuard){.latched=true};x.percent=4;
 for(int i=0;i<3;i++)power_feed(&battery,&x);
 assert(battery.latched&&battery.saying_goodnight);
 x.ma=30;power_feed(&battery,&x);assert(!battery.saying_goodnight&&battery.latched);
 x.percent=6;power_feed(&battery,&x);power_feed(&battery,&x);assert(battery.latched);
 power_feed(&battery,&x);assert(!battery.latched&&!battery.eco);
 x.ma=-45;x.percent=3;power_feed(&battery,&x);assert(!battery.low_count);
 x.percent=255;power_feed(&battery,&x);assert(!battery.valid&&!battery.saying_goodnight);
 x.percent=0;x.mv=0;for(int i=0;i<4;i++)power_feed(&battery,&x);
 assert(!battery.valid&&!battery.saying_goodnight);
 x.mv=3600;x.ma=0;x.discharging=false;
 for(int i=0;i<4;i++)power_feed(&battery,&x);
 assert(!battery.saying_goodnight);
 assert(!memcmp(&before,&save,sizeof save));
 battery=(PowerGuard){0};warned=false;hint_until=0;memcpy(&a,ui,sizeof a);
}
int main(void){
 fb=malloc(480*480*2);setup();assert(images&&fb);test_menu_navigation();tap(200,160);assert(a.page==HOME);
 SavedV1 legacy={.tag=0x544e3031,.total=2,.last=430,.city=7,.heart=70,.wins=2,.story=6};legacy.ids[0]=9;legacy.ids[1]=429;legacy.tastes[17]=6;
 assert(load_archive(&legacy,sizeof legacy)&&save.ids[1]==429&&save.heart==70&&save.last==430&&save.tastes[17]==6);
 legacy.ids[0]=430;assert(!load_archive(&legacy,sizeof legacy));
 Saved current=save;a.page=GUIDE;assert(load_archive(&current,sizeof current)&&a.page==HOME);
 save.follow=1;save.seen=17;save.chatCount=4;clear_test_data();
 assert(save.tag==0x544e3032&&save.city==7&&save.follow&&save.heart==55&&!save.total&&!save.wins&&!save.seen&&!save.chatCount&&!save.tastes[17]&&!save.last&&!save.ids[1]);save.follow=0;
 test_power();test_lighting();test_locations();
 tap(44,20);tap(252,329);assert(save.follow);card(0,HOME);tap(300,444);assert(save.city==3);done();tap(414,347);assert(!save.total);
 tap(44,20);tap(84,113);assert(!save.follow&&save.city==7);
 tap(69,427);assert(a.page==GAME);tap(70,183);assert(a.page==ALBUM);shot("album.raw");
 for(int i=0;i<12;i++){tap(80+i%3*135,140+i/3*63);assert(a.album==i&&a.page==ACT);render();tap(70,420);assert(a.album==(i+1)%12);tap(230,430);assert(a.page==ALBUM);}
 tap(425,45);assert(a.page==HOME);tap(418,24);tap(50,436);assert(save.chatCount==1);home();
 touch(390,135,-230,5);assert(a.page==INDEX);shot("index.raw");
 for(int i=0;i<14;i++){list(i);assert(a.n>=100);if(i==1||i==13)shot(i==1?"whisky.raw":"baijiu.raw");}
 FILE *summary=fopen("rendered.tsv","w");assert(summary);
 for(int i=0;i<NUM;i++){
  card(i,INDEX);render();assert(a.rows[a.index]==i);
  const struct Sprite *s=bottles+i;
#ifdef STAGING
  if(!s->w)continue;
#else
  assert(s->w&&s->h&&s->colors>8&&s->colors<=256);
#endif
  unsigned long long h=1469598103934665603ULL;
  int pixels=0;for(int j=71;j<253;j++)for(int k=16;k<225;k++){
   uint16_t c=fb[j*W+k];
   h=(h^(unsigned long long)c)*1099511628211ULL;
   if(c!=rgb(PAPER))pixels++;
  }
  assert(pixels>=100);
  fprintf(summary,"%d\t%016llx\t%d\n",i,h,pixels);
  if(i==1415||i==1419||i==1434||i==1435||i==1439||i==1441||i==1598||i==448||i==517||i==1052){
   char n[36];snprintf(n,sizeof n,"example%d.raw",i);shot(n);
  }
 }
 fclose(summary);
 for(int i=0;i<NUM;i++){
 #ifdef STAGING
  if(!bottles[i].w)continue;
 #endif
  uint32_t fingerprint[3];a.cur=i;a.companion=0;a.phase=0;
  for(int k=0;k<3;k++){
   a.served_ms=drink_clock_ms()-(k==0?0:k==1?300000:900000);
   bar(0,"","",false);assert(a.level==k);
   uint32_t hash=2166136261u;
   for(int y=178;y<300;y++)for(int x=345;x<471;x++)hash=(hash^fb[y*480+x])*16777619u;
   fingerprint[k]=hash;
  }
  if(fingerprint[0]==fingerprint[1]||fingerprint[1]==fingerprint[2]||fingerprint[0]==fingerprint[2]){
    printf("glass collision #%d\n",i);return 14;
  }
 }
 a.cur=-1;

 for(int i=0;i<NUM;i+=48){
   rect(0,0,480,480,BG);
   for(int n=0;n<48&&n+i<NUM;n++){
    int col=n%8,row=n/8;vessel(n+i,30+col*60,(row+1)*80,79);
   }
   char out[40];snprintf(out,sizeof out,"sprite%04d.raw",i);FILE *f=fopen(out,"wb");
   assert(f&&fwrite(fb,2,W*W,f)==W*W);fclose(f);
 }

 card(440,INDEX);shot("newcard.raw");card(96,INDEX);shot("card.raw");tap(345,444);assert(save.total==1&&a.phase==1);for(int j=0;j<5;j++)tick();shot("pour.raw");for(int j=0;j<8;j++)tick();
 assert(!a.phase&&a.cur==96);shot("bar.raw");tap(414,347);assert(!save.total);
 card(10,INDEX);tap(134,440);tap(425,351);assert(!save.total&&save.tastes[10]==1);
 for(int j=0;j<48;j++){card(j,INDEX);order(false);done();}
 home();touch(10,210,240,0);assert(a.page==SHELF);shot("shelf.raw");touch(200,300,0,-100);assert(a.top==0&&a.page==SHELF);
 a.sy=75;a.sx=200;a.dragTop=a.top;a.dragged=0;
 assert(!shelfDrag(213,85)&&!a.dragged);assert(shelfDrag(202,161)&&a.top==86);
 assert(shelfDrag(202,420)&&a.top==291);assert(!shelfDrag(202,455)&&a.top==291);
 shot("top.raw");tap(21,54);assert(a.page==DETAIL&&a.detail==40);tap(239,24);assert(a.top==291);
 a.dragged=0;a.dragTop=291;a.sy=447;assert(shelfDrag(204,53)&&a.top==0);
 a.dragged=0;touch(200,100,0,97);assert(a.top==97);tap(19,334);assert(a.detail==0&&a.page==DETAIL);shot("detail.raw");
 tap(55,435);assert(a.page==CARD);tap(250,30);assert(a.page==SHELF&&a.top==97);
 tap(19,334);tap(240,436);assert(a.page==REMOVE);shot("remove.raw");tap(72,278);assert(save.total==48&&a.page==DETAIL);
 tap(240,436);tap(331,282);assert(save.total==47&&save.ids[0]==1&&a.page==SHELF);
 tap(19,334);tap(409,436);assert(a.page==HOME);
 save.total=0;int sample[]={1,0,3,4,10,7,2,6,5,10,6,1,2,4,0,3,7,1,2,4,6,8,10,11};
 for(int j=0;j<24;j++){card(sample[j],INDEX);order(false);done();}
 cabinet();shot("salon.raw");tap(330,247);assert(a.page==DETAIL&&count(7)==2);tap(240,433);tap(341,283);assert(count(7)==1&&save.total==23);
 card(NUM-1,HOME);order(false);done();assert(save.last==NUM);cabinet();tap(453,45);assert(a.page==DETAIL);tap(67,430);tap(401,30);assert(a.page==HOME);
 save.total=0;for(int j=0;j<24;j++){card((j*49+430)%NUM,INDEX);order(false);done();}cabinet();shot("newitems.raw");home();
 assert(drink_level(0)==0&&drink_level(299999)==0&&drink_level(300000)==1&&drink_level(899999)==1&&drink_level(900000)==2);
 a.chatStyle=5;card(10,INDEX);order(false);done();assert(a.lastStage==0&&!strcmp(a.line,beside[0][0]));shot("company.raw");
 int beginning=a.t;
 a.t=beginning+1499;tick();assert(a.lastStage==1&&!strcmp(a.line,beside[1][5]));shot("companyHalf.raw");
 a.t=beginning+4499;tick();assert(a.lastStage==2&&!strcmp(a.line,beside[2][4]));shot("companyEmpty.raw");
 card(10,INDEX);order(false);done();assert(a.chatStyle==1);cabinet();a.t+=4510;tick();assert(a.lastStage==0);
 home();render();tick();assert(a.lastStage==2&&!strcmp(a.line,beside[2][5]));
 home();tick();assert(!strcmp(a.line,welcome[save.city]));
 for(int row=0;row<3;row++)for(int col=0;col<6;col++)assert(span(beside[row][col],18)<548);
 clear_test_data();
 int timed[]={0,1434,8,10,9,12,11,1541,1415,4};
 for(int i=0;i<10;i++){
  card(timed[i],INDEX);order(true);a.t+=12;done();home();assert(!a.level);
  int start=a.t;char name[40];
  snprintf(name,sizeof name,"fresh%d.raw",i);shot(name);
  a.t=start+1499;tick();assert(a.level==1);snprintf(name,sizeof name,"half%d.raw",i);shot(name);
  cabinet();a.t=start+4498;tick();home();render();assert(a.level==1);
  tick();assert(a.level==2);snprintf(name,sizeof name,"empty%d.raw",i);shot(name);
 }
 clear_test_data();home();
 save.total=999;save.seen=0;save.best=18;save.chatCount=3;save.tastes[1434]=7;
 card(1434,INDEX);order(false);done();assert(save.total==1000&&(save.seen&GOLD_CUP));shot("gold.raw");
 tap(86,250);assert(a.pose==7);tap(414,347);assert(save.total==999&&!(save.seen&GOLD_CUP));
 card(1434,INDEX);order(false);done();assert(save.total==1000&&(save.seen&GOLD_CUP));
 for(int j=0;j<24;j++){card(1415+j,INDEX);order(false);done();}
 assert(save.total==LIMIT&&full());cabinet();shot("full.raw");
 tap(69,418);assert(a.page==CLEAR_RACK);shot("clear.raw");tap(78,300);assert(a.page==SHELF&&save.total==LIMIT);
 card(1437,INDEX);Saved capped=save;order(false);assert(a.page==CLEAR_RACK&&!memcmp(&save,&capped,sizeof save));
 touch(348,283,0,130);assert(a.page==CARD&&full());order(true);done();assert(save.total==LIMIT&&save.tastes[1437]);
 a.detail=4;remove_entry();assert(full()&&save.total==1023);card(1416,INDEX);order(false);assert(a.page==CLEAR_RACK);
 tap(348,286);assert(!full()&&!save.total&&!save.ids[999]&&!save.place[999]&&a.cur==-1&&save.best==18&&save.chatCount==3&&save.tastes[1434]==7&&(save.seen&GOLD_CUP));shot("afterclear.raw");
 card(1434,INDEX);order(false);done();assert(save.total==1);
 clear_test_data();home();
 quiz();int seen[NQUIZ]={0};for(int j=0;j<NQUIZ;j++){assert(!seen[a.q]++);tap(75+a.right*160,422);assert(a.page==SCORE);tap(75,422);}assert(save.wins==NQUIZ);
 pairs();for(int i=0;i<12;i++)for(int j=i+1;j<12;j++)if(a.match[i]==a.match[j]){tap(33+i%4*114,90+i/4*124);tap(33+j%4*114,90+j/4*124);}
 assert(a.matched==4095);strcpy(a.query,"BF389");list(-1);assert(a.n==1&&a.rows[0]==4);
 strcpy(a.query,"MACALLAN");list(-1);assert(a.n>3);printf("PASS %d cards, 14 categories, migration, nearest, follow, 12 acts, delete one, scroll, home, search, %d quizzes, pair, pour, undo, 0/5/15 min, company, golden cup, 1024 cap, clear\n",NUM,NQUIZ);return 0;
}
