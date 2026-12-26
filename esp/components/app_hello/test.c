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
 save.total=0;save.wins=0;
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
 for(int i=0;i<NUM;i++){card(i,INDEX);render();assert(a.rows[a.index]==i);}
 card(440,INDEX);shot("newcard.raw");card(96,INDEX);shot("card.raw");tap(345,444);assert(save.total==1&&a.phase==1);for(int j=0;j<5;j++)tick();shot("pour.raw");for(int j=0;j<8;j++)tick();
 assert(!a.phase&&a.cur==96);shot("bar.raw");tap(414,347);assert(!save.total);
 card(10,INDEX);tap(134,440);tap(425,351);assert(!save.total&&save.tastes[10]==1);
 for(int j=0;j<48;j++){card(j,INDEX);order(false);done();}
 home();touch(10,210,240,0);assert(a.page==SHELF);shot("shelf.raw");touch(200,300,0,-100);assert(a.top==97);tap(19,334);assert(a.detail==0&&a.page==DETAIL);shot("detail.raw");
 tap(55,435);assert(a.page==CARD);tap(250,30);assert(a.page==SHELF&&a.top==97);
 tap(19,334);tap(240,436);assert(a.page==REMOVE);shot("remove.raw");tap(72,278);assert(save.total==48&&a.page==DETAIL);
 tap(240,436);tap(331,282);assert(save.total==47&&save.ids[0]==1&&a.page==SHELF);
 tap(19,334);tap(409,436);assert(a.page==HOME);
 save.total=0;int sample[]={1,0,3,4,10,7,2,6,5,10,6,1,2,4,0,3,7,1,2,4,6,8,10,11};
 for(int j=0;j<24;j++){card(sample[j],INDEX);order(false);done();}
 cabinet();shot("salon.raw");tap(330,247);assert(a.page==DETAIL&&count(7)==2);tap(240,433);tap(341,283);assert(count(7)==1&&save.total==23);
 card(NUM-1,HOME);order(false);done();assert(save.last==NUM);cabinet();tap(453,45);assert(a.page==DETAIL);tap(67,430);tap(401,30);assert(a.page==HOME);
 save.total=0;for(int j=0;j<24;j++){card((j*49+430)%NUM,INDEX);order(false);done();}cabinet();shot("newitems.raw");home();
 quiz();int seen[NQUIZ]={0};for(int j=0;j<NQUIZ;j++){assert(!seen[a.q]++);tap(75+a.right*160,422);assert(a.page==SCORE);tap(75,422);}assert(save.wins==NQUIZ);
 pairs();for(int i=0;i<12;i++)for(int j=i+1;j<12;j++)if(a.match[i]==a.match[j]){tap(33+i%4*114,90+i/4*124);tap(33+j%4*114,90+j/4*124);}
 assert(a.matched==4095);strcpy(a.query,"BF389");list(-1);assert(a.n==1&&a.rows[0]==4);
 strcpy(a.query,"MACALLAN");list(-1);assert(a.n>3);printf("PASS %d cards, 14 categories, migration, nearest, follow, 12 acts, delete one, scroll, home, search, %d quizzes, pair, pour, undo\n",NUM,NQUIZ);return 0;
}
