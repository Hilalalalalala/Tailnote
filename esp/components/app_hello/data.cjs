const fs=require('fs');process.chdir(__dirname);
const d=require('./database.json'),str=JSON.stringify;
const row=a=>'{'+a.map(s=>str(s)).join(',')+'}';
const pinyin=new Intl.Collator('zh-CN-u-co-pinyin');
const initials=s=>[...s].map(c=>{
 if(/[0-9A-Za-z]/.test(c))return c.toUpperCase();
 if(!/[一-鿿]/.test(c))return '';
 let v='A';[...'阿八嚓哒妸发旮哈击喀垃妈拿噢啪期然撒塌挖昔压匝'].forEach((start,i)=>{if(pinyin.compare(c,start)>=0)v='ABCDEFGHJKLMNOPQRSTWXYZ'[i]});return v
}).join('');
const db=`#define NUM ${d.rows.length}
#define NQUIZ ${d.quiz.length}
#define NSTORY ${d.story.length}
static const struct Drink {const char *name,*en,*info,*method,*flavor,*line;int category,cup,mood,open,pour;const char *code;} drinks[NUM]={
${d.rows.map(r=>row([...r,initials(r[0])])).join(',\n')}};
static const int ordering[]= ${row(d.order)};
static const char *const cats[]=${row(d.chapters)}, *const cities[]=${row(d.town)}, *const welcome[]=${row(d.townLine)};
static const char *const stories[][5]={${d.story.map(row).join(',\n')}};
static const struct Q {const char *prompt;int a,b,c,visual;} questions[NQUIZ]={${d.quiz.map(row).join(',\n')}};\n`;
fs.writeFileSync('db.h',db);
console.log('db.h updated. Run make_glyphs.py with the licensed OTF to refresh letters.h.');
