#define TEST_UI 1
#define TN_ASSET_PATH "pictures.bin"
#include "app_hello.c"
#include <assert.h>
static void shot(const char *file){render();FILE *f=fopen(file,"wb");assert(f);fwrite(fb,2,W*W,f);fclose(f);}
static void tap(int x,int y){touch(x,y,0,0);}
int main(void){
 fb=malloc(480*480*2);setup();assert(images&&fb);tap(200,160);assert(a.page==HOME);
 SavedV1 legacy={.tag=0x544e3031,.total=2,.last=430,.city=7,.heart=70,.wins=2,.story=6};legacy.ids[0]=9;legacy.ids[1]=429;legacy.tastes[17]=6;
 assert(load_archive(&legacy,sizeof legacy)&&save.ids[1]==429&&save.heart==70&&save.last==430&&save.tastes[17]==6);
 legacy.ids[0]=430;assert(!load_archive(&legacy,sizeof legacy));
 Saved current=save;assert(load_archive(&current,sizeof current));
 save.follow=1;save.seen=17;save.chatCount=4;clear_test_data();
 assert(save.tag==0x544e3032&&save.city==7&&save.follow&&save.heart==55&&!save.total&&!save.wins&&!save.seen&&!save.chatCount&&!save.tastes[17]&&!save.last&&!save.ids[1]);save.follow=0;
 tap(44,20);assert(a.page==CITIES);shot("city.raw");
 tap(242,400);assert(a.page==LOCATE);tap(74,124);assert(a.page==HOME&&save.city==8);
 tap(44,20);tap(230,408);tap(364,400);assert(a.page==LOCATE&&a.locating==LOC_SEARCH);tick();assert(a.locating==LOC_OFFLINE);shot("offline.raw");tap(220,400);assert(a.page==GEO);
 strcpy(a.coords[0],"22.54");strcpy(a.coords[1],"114.06");tap(345,400);assert(save.city==7&&a.page==HOME);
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
