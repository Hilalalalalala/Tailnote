#define TEST_UI 1
#define TN_ASSET_PATH "pictures.bin"
#include "app_hello.c"
#include <assert.h>
static void shot(const char *file){render();FILE *f=fopen(file,"wb");assert(f);fwrite(fb,2,W*W,f);fclose(f);}
static void tap(int x,int y){touch(x,y,0,0);}
int main(void){
 fb=malloc(480*480*2);setup();assert(images&&fb);tap(200,160);assert(a.page==HOME);
 touch(390,135,-230,5);assert(a.page==INDEX);shot("index.raw");
 tap(342,232);assert(a.page==LIST&&a.n==24);shot("list.raw");
 for(int i=0;i<NUM;i++){card(i,INDEX);render();assert(a.rows[a.index]==i);}
 card(96,INDEX);shot("card.raw");tap(345,444);assert(save.total==1&&a.phase==1);for(int j=0;j<5;j++)tick();shot("pour.raw");for(int j=0;j<8;j++)tick();
 assert(!a.phase&&a.cur==96);shot("bar.raw");tap(414,347);assert(!save.total);
 card(10,INDEX);tap(134,440);tap(425,351);assert(!save.total&&save.tastes[10]==1);
 for(int j=0;j<48;j++){card(j,INDEX);order(false);done();}
 touch(10,210,240,0);assert(a.page==SHELF);shot("shelf.raw");touch(200,300,0,-100);assert(a.top==1);tap(19,334);assert(a.detail==0);home();
 quiz();int seen[NQUIZ]={0};for(int j=0;j<NQUIZ;j++){assert(!seen[a.q]++);tap(75+a.right*160,422);assert(a.page==SCORE);tap(75,422);}assert(save.wins==NQUIZ);
 pairs();for(int i=0;i<12;i++)for(int j=i+1;j<12;j++)if(a.match[i]==a.match[j]){tap(33+i%4*114,90+i/4*124);tap(33+j%4*114,90+j/4*124);}
 assert(a.matched==4095);strcpy(a.query,"BF389");list(-1);assert(a.n==1&&a.rows[0]==4);printf("PASS 430 cards; 442 quizzes; pair game; BF389; shelf; swipe; pour; undo; taste\n");return 0;
}
