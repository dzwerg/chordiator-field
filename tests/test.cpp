#include <cassert>
#include <cstdlib>
#include <vector>
#include <cstdio>
#include <cstring>
#include <string>
#include "../chordiator.cpp"
extern "C" const Op1fCard op1f_card_chordiator={};
static std::vector<unsigned> ons,times,offs,offtimes; static bool live[128]; static unsigned sim_time, pulse_us=5000, pulse_count;
unsigned op1f_ms(){return (sim_time/16667)*16;} // Deliberately coarse; sequencer must not use this.
unsigned op1f_mask(){return 0;}void op1f_unmask(unsigned){}
int op1f_note_on(const Op1fCard*,unsigned n,unsigned v,unsigned){assert(n<128&&v&&v<128&&!live[n]);live[n]=true;ons.push_back(n);times.push_back(sim_time);return 1;}
int op1f_note_off(const Op1fCard*,unsigned n,unsigned){assert(live[n]);live[n]=false;offs.push_back(n);offtimes.push_back(sim_time);return 1;}
int op1f_page_stand_in(const Op1fCard*,unsigned,void*){return 1;}static bool capture_menu; static std::vector<std::string> menu_labels; static int thumb_y; static bool rootless_label; static char row_label[48],row_notes[48];static int row_label_x;
static char gui_title[48],gui_mode[48],gui_rate[48];static int gui_rate_x,gui_mode_x,gui_note_x;static unsigned play_pixels,hold_colour,hold_label_colour;static bool hold_label_seen;static bool capture_gui;
struct DrawLabel {int x,y,w,h;unsigned colour;std::string value;};
static bool capture_roll;static std::vector<DrawLabel> roll_labels;
int op1f_paint_text(void*,int x,int y,const char* s,unsigned colour,int scale){if(capture_roll)roll_labels.push_back({x,y,(int)text_width(s,scale),7*scale,colour,s});if(capture_menu&&x==12)menu_labels.push_back(s);if(y==188){if(colour==red){assert(strlen(s)<sizeof(row_label));strcpy(row_label,s);row_label_x=x;if(strcmp(s,"ROOTLESS")==0)rootless_label=true;}else if(colour==yellow){strcpy(gui_mode,s);gui_mode_x=x;}else if(colour==white){strcpy(gui_rate,s);gui_rate_x=x;}}if(y==26&&colour==blue)strcpy(gui_title,s);if(y==27&&colour==white){assert(strlen(s)<sizeof(row_notes));strcpy(row_notes,s);gui_note_x=x;}if(capture_gui){assert(x>=0&&y>=0&&x+(int)text_width(s,scale)<=480&&y+7*scale<=204);if(y==27&&colour==white)assert(x+(int)text_width(s,scale)<=366);if(!strcmp(s,"HOLD")){assert(x==422&&y==26);hold_label_seen=true;hold_label_colour=colour;}}return *s?(6*strlen(s)-1)*scale:0;}
struct DrawRect {int x,y,w,h;unsigned colour;};
static std::vector<DrawRect> roll_rects;
void op1f_paint_box(void*,int x,int y,int w,int h,unsigned colour){if(capture_roll)roll_rects.push_back({x,y,w,h,colour});if(capture_menu&&x==464&&w==6&&h==184*5/(SET_EXIT+1))thumb_y=y;if(capture_gui){assert(x>=0&&y>=0&&w>0&&h>0&&x+w<=480&&y+h<=240);if(!(x==0&&y==0&&w==480&&h==240))assert(y+h<=204);if(colour==green){assert(x>=376&&x+w<=384&&y>=26&&y+h<=41);++play_pixels;}if(x==402&&y==25)hold_colour=colour;}}

static void eq(std::initializer_list<unsigned> ns){std::vector<unsigned> expected(ns);if(ons!=expected){fprintf(stderr,"mode %d actual:",mode);for(auto n:ons)fprintf(stderr," %u",n);fprintf(stderr," expected:");for(auto n:expected)fprintf(stderr," %u",n);fprintf(stderr,"\n");abort();}}
static void advance(unsigned count){while(count--){sim_time+=pulse_us;Op1fTick t={32,0,pulse_count%48,pulse_count++,6000000000ull/(96ull*pulse_us)>0xffffffffu?0u:(unsigned)(6000000000ull/(96ull*pulse_us)),pulse_us,0,0};chordiator_tick(&t);}}
static void key(unsigned note,unsigned what,unsigned vel=100){Op1fKey k={32,what,0,(int)note-60,note,vel,0,OP1F_FROM_KEYS};chordiator_key(&k);}
static void clean(){assert(!active);for(bool b:live)assert(!b);}
static void start(unsigned md,int rt=10,unsigned ct=0){chordiator_run(0,OP1F_RUN_STOP);chordiator_run(0,OP1F_RUN_ON);arp_mode=0;playback_once=0;mode=md;rate=rt;type=ct;bpm=120;gate=80;voicing=0;swing=humanize=accent=velocity_setting=0;strum_delay=12;meter=0;multi_pause=30;octave_range=1;menu_open=menu_edit=0;set_hold(0);ons.clear();offs.clear();times.clear();offtimes.clear();sim_time=0;pulse_count=0;}
static void test_mode(unsigned md,std::initializer_list<unsigned> expected){start(md);key(62,OP1F_DOWN);key(62,OP1F_UP);advance(1000);eq(expected);clean();}
static void priority(){start(1);key(60,OP1F_DOWN);advance(1);advance(20);key(62,OP1F_DOWN);advance(54);eq({60,64,67});advance(1);eq({60,64,67,62});advance(20);key(62,OP1F_UP);advance(54);eq({60,64,67,62,66,69});advance(1);eq({60,64,67,62,66,69,60});key(60,OP1F_UP);advance(75);eq({60,64,67,62,66,69,60,64,67});clean();
 start(1);key(60,OP1F_DOWN);key(60,OP1F_UP);advance(1);advance(20);key(62,OP1F_DOWN);key(62,OP1F_UP);advance(130);eq({60,64,67,62,66,69});clean();
 start(1);key(60,OP1F_DOWN);advance(1);key(62,OP1F_DOWN);key(62,OP1F_UP);advance(75);eq({60,64,67,60});key(60,OP1F_UP);advance(75);clean();
 start(0);key(60,OP1F_DOWN);advance(1);key(62,OP1F_DOWN);key(64,OP1F_DOWN);advance(25);assert(last_root==64);key(64,OP1F_UP);advance(25);assert(last_root==62);key(62,OP1F_UP);advance(25);assert(last_root==60);key(60,OP1F_UP);advance(25);clean();}
static void off(){start(18,off_rate);key(60,OP1F_DOWN);advance(1);eq({60,64,67});advance(2000);eq({60,64,67});assert(live[60]&&live[64]&&live[67]);key(62,OP1F_DOWN);advance(1);eq({60,64,67,62,66,69});key(62,OP1F_UP);advance(1);eq({60,64,67,62,66,69,60,64,67});key(60,OP1F_UP);advance(1);clean();
 start(1);key(60,OP1F_DOWN);advance(1);rate=off_rate;advance(75);eq({60,64,67,60,64,67});assert(sustaining&&active);rate=10;advance(1);assert(!sustaining&&active);key(60,OP1F_UP);advance(75);clean();
 start(0,off_rate);key(60,OP1F_DOWN);advance(1);chordiator_run(0,OP1F_RUN_STOP);clean();assert(!sustaining);}
static void ping(){// Use a four-note chord. Look up the actual major seventh definition.
 unsigned ct=0;for(unsigned i=0;i<chord_count;++i)if(chords[i].n==4&&chords[i].steps[1]==4&&chords[i].steps[2]==7&&chords[i].steps[3]==11){ct=i;break;}assert(ct);
 start(3,10,ct);key(60,OP1F_DOWN);advance(25*11+1);eq({60,64,67,71,67,64,60,64,67,71,67,64});
 start(4,10,ct);key(60,OP1F_DOWN);advance(25*11+1);eq({71,67,64,60,64,67,71,67,64,60,64,67});
 start(5,10,ct);key(60,OP1F_DOWN);advance(25*11+1);eq({60,64,67,71,71,67,64,60,60,64,67,71});
 start(6,10,ct);key(60,OP1F_DOWN);advance(25*11+1);eq({71,67,64,60,60,64,67,71,71,67,64,60});
 start(3,10,ct);key(60,OP1F_DOWN);advance(1);key(62,OP1F_DOWN);advance(25*7);eq({60,64,67,71,67,64,60,62});key(62,OP1F_UP);advance(25*7);assert(last_root==60);}
static void timing(){for(unsigned pulse: {2604u,5208u,10416u}){pulse_us=pulse;start(11);key(62,OP1F_DOWN);key(62,OP1F_UP);advance(200);eq({62,66,69});assert(times[0]<times[1]&&times[1]<times[2]);assert(times[1]-times[0]>=pulse);assert(offtimes[0]>=times[2]);clean();start(1);key(62,OP1F_DOWN);advance(300);assert(times.size()>3);for(unsigned i=1;i<times.size();++i){unsigned d=times[i]-times[0], ideal=i*125000;assert(d>=ideal&&d-ideal<pulse);}}
 pulse_us=5000;start(13);key(62,OP1F_DOWN);key(62,OP1F_UP);advance(76);eq({62,66,69});assert(offtimes[0]>=times[2]);clean();}
static void voice_test(){
 for(unsigned vc=1;vc<=3;++vc){
   start(0,off_rate);voicing=vc;key(60,OP1F_DOWN);advance(1);
   if(vc==1)eq({48,55,60,64});
   if(vc==2)eq({48,52,55,60,64});
   if(vc==3)eq({48,55,60,64,67,72});
   advance(100);assert(ons.size()==vc+3);key(60,OP1F_UP);advance(1);clean();
 }
 start(1);key(60,OP1F_DOWN);advance(1);voicing=1;advance(74);eq({60,64,67});advance(1);eq({60,64,67,48});assert(last_voicing==1);key(60,OP1F_UP);advance(100);eq({60,64,67,48,55,60,64});clean();
 start(3);key(60,OP1F_DOWN);advance(1);voicing=1;advance(125);eq({60,64,67,64,60,48});assert(last_voicing==1);key(60,OP1F_UP);advance(175);clean();
 start(0,off_rate);key(60,OP1F_DOWN);advance(1);voicing=3;advance(1);eq({60,64,67,48,55,60,64,67,72});key(60,OP1F_UP);advance(1);clean();
 visible=1;Op1fInput e={40,OP1F_TURN,1,1,0,0,1,1,nullptr,OP1F_KEY_THREAD};voicing=0;gate=80;bpm=120;assert(chordiator_input(&e)==1&&voicing==0&&gate==80&&bpm==120);e.key=2;assert(chordiator_input(&e)==1&&gate==80&&voicing==0);e.key=3;e.shift=0;assert(chordiator_input(&e)==1&&bpm==120&&voicing==1);
 for(unsigned v=0;v<8;++v)for(unsigned t=0;t<54;++t)for(unsigned m=0;m<30;++m)for(unsigned r=0;r<128;++r){
   make_cycle(r,100,m,t,10,120,80,v);assert(step_count&&step_count<=step_max&&pitch_count&&pitch_count<=pitch_max);
   unsigned mask=0,want=0;for(unsigned i=0;i<chords[t].n;++i)want|=1u<<pc(r+chords[t].steps[i]);
   for(unsigned i=0;i<pitch_count;++i){assert(pitches[i]<128);assert(i==0||pitches[i]>pitches[i-1]);mask|=1u<<pc(pitches[i]);}if(v>=4){want&=~(1u<<pc(r));}assert(mask==want);
   if(m<28&&v>0&&v<4)assert(pitch_count==(chords[t].n>v+3?chords[t].n:v+3));
   if(m<28&&v>=4){unsigned base=chords[t].n-1,target=v==4?base:v-1;assert(pitch_count==(base>target?base:target));}
   for(unsigned i=0;i<step_count;++i)assert(steps[i].mask&&(steps[i].mask>>pitch_count)==0&&steps[i].offset<cycle_us);
 }
}
static void hold_test(){
 start(1);visible=1;Op1fInput e={40,OP1F_TURN,3,1024,0,0,1,1,nullptr,OP1F_KEY_THREAD};
 assert(chordiator_input(&e)==1&&hold_enabled&&voicing==0&&bpm==120);advance(20);clean();
 key(60,OP1F_DOWN);key(60,OP1F_UP);advance(76);eq({60,64,67,60});
 key(62,OP1F_DOWN);advance(75);assert(last_root==62);key(62,OP1F_UP);advance(75);assert(last_root==62);
 e.turn=-1024;assert(chordiator_input(&e)==1&&!hold_enabled);advance(75);clean();
 start(1);set_hold(1);key(60,OP1F_DOWN);advance(1);key(62,OP1F_DOWN);advance(75);assert(last_root==62);key(62,OP1F_UP);advance(75);assert(last_root==60);key(60,OP1F_UP);advance(75);assert(last_root==60);set_hold(0);advance(75);clean();
 start(0,off_rate);set_hold(1);key(60,OP1F_DOWN);key(60,OP1F_UP);advance(100);eq({60,64,67});assert(live[60]);key(62,OP1F_DOWN);advance(1);key(62,OP1F_UP);advance(1);eq({60,64,67,62,66,69});set_hold(0);advance(1);clean();
 start(0,off_rate);set_hold(1);key(60,OP1F_DOWN);advance(1);chordiator_run(0,OP1F_RUN_STOP);clean();chordiator_run(0,OP1F_RUN_ON);advance(10);clean();
}
static void rootless_test(){
 start(0,off_rate);voicing=4;key(60,OP1F_DOWN);advance(1);eq({64,67});
 visible=1;Op1fFrame f={40,&op1f_card_chordiator,(void*)1,0};rootless_label=false;chordiator_frame(&f);assert(rootless_label);
 voicing=5;advance(1);eq({64,67,52,55,64,67});
 voicing=0;advance(1);rootless_label=false;chordiator_frame(&f);assert(!rootless_label);key(60,OP1F_UP);advance(1);clean();
 start(1);voicing=4;key(60,OP1F_DOWN);advance(1);voicing=0;advance(1);rootless_label=false;chordiator_frame(&f);assert(rootless_label);advance(49);assert(last_voicing==0);rootless_label=false;chordiator_frame(&f);assert(!rootless_label);key(60,OP1F_UP);advance(75);clean();
 start(0,off_rate);set_hold(1);voicing=7;key(60,OP1F_DOWN);key(60,OP1F_UP);advance(1);eq({52,55,64,67,76,79});assert(active);set_hold(0);advance(1);clean();
 visible=1;Op1fInput e={40,OP1F_TURN,3,1,0,0,0,1,nullptr,OP1F_KEY_THREAD};voicing=3;for(int i=4;i<=7;++i){assert(chordiator_input(&e)==1&&voicing==i);}chordiator_input(&e);assert(voicing==8);
}
static void extended(){
 unsigned a[pitch_max];auto check=[&](unsigned v,std::initializer_list<unsigned> expected){unsigned n=build_pitches(60,3,0,v,a);assert(std::vector<unsigned>(a,a+n)==std::vector<unsigned>(expected));};
 check(8,{60,64,67,71});check(9,{60,67,76,83});check(10,{55,60,64,71});check(11,{52,60,67,71});check(12,{64,67,71,72});check(13,{67,71,72,76});check(14,{71,72,76,79});check(15,{48,60,64,67,71});check(16,{60,64,71});check(17,{64,71});
 test_mode(24,{62,66,69});test_mode(25,{62,66,69,66,69});test_mode(26,{62,66,69,69,66,69});test_mode(27,{62,62,66,66,69,69});test_mode(28,{62,66,69,74,78,81});test_mode(29,{81,78,74,69,66,62});
 start(23);key(62,OP1F_DOWN);advance(50);eq({62,66,69,69,66,62});key(62,OP1F_UP);advance(50);clean();
 start(1);visible=1;Op1fInput e={40,OP1F_DOWN,57,0,0,0,0,1,nullptr,OP1F_KEY_THREAD};assert(chordiator_input(&e)&&menu_open&&!menu_edit);e.what=OP1F_TURN;e.key=3;e.turn=1024;assert(chordiator_input(&e)&&menu_index==SET_GATE);assert(chordiator_input(&e)&&menu_index==SET_SWING);e.what=OP1F_DOWN;e.key=57;assert(chordiator_input(&e)&&menu_edit);e.what=OP1F_TURN;e.key=3;assert(chordiator_input(&e)&&swing==1&&bpm==120);e.what=OP1F_DOWN;e.key=57;assert(chordiator_input(&e)&&!menu_edit);for(unsigned i=SET_SWING;i<SET_EXIT;++i){e.what=OP1F_TURN;e.key=3;assert(chordiator_input(&e));}assert(menu_index==SET_EXIT&&menu_top==SET_EXIT+1-menu_rows);e.what=OP1F_DOWN;e.key=57;assert(chordiator_input(&e)&&!menu_open);
 start(1);swing=50;humanize=100;accent=100;velocity_setting=90;octave_range=4;make_cycle(60,100,1,0,10,120,80,0);assert(pitch_count==12&&steps[1].offset>=interval_us+interval_us/2&&cycle_vel==90);for(unsigned i=1;i<step_count;++i)assert(steps[i].offset>steps[i-1].offset&&steps[i].offset<cycle_us);
 for(unsigned v=0;v<18;++v)for(unsigned t=0;t<54;++t)for(unsigned m=0;m<30;++m)for(unsigned r: {0u,1u,60u,126u,127u})for(unsigned range=1;range<=4;++range){octave_range=range;make_cycle(r,100,m,t,10,120,80,v);assert(step_count&&step_count<=step_max&&pitch_count&&pitch_count<=pitch_max);unsigned mask=0,want=0;for(unsigned i=0;i<chords[t].n;++i)want|=1u<<pc(r+chords[t].steps[i]);for(unsigned i=0;i<pitch_count;++i){assert(pitches[i]<128);assert(i==0||pitches[i]>pitches[i-1]);mask|=1u<<pc(pitches[i]);}if(is_rootless(v))want&=~(1u<<pc(r));if(v<16)assert(mask==want);else assert((mask&~want)==0);for(unsigned i=0;i<step_count;++i){assert(steps[i].mask&&(steps[i].mask>>pitch_count)==0&&steps[i].offset<cycle_us);if(i)assert(steps[i].offset>=steps[i-1].offset);}}
 start(0);
}
static void voicing_label_test(){
 Op1fFrame f={40,&op1f_card_chordiator,(void*)1,0};
 auto check=[&](unsigned v){row_label[0]=row_notes[0]=0;chordiator_frame(&f);assert(strcmp(row_label,voicing_names[v])==0);assert(row_label_x>=gui_mode_x+(int)row_width(strlen(gui_mode))+12);assert(row_label_x+(int)row_width(strlen(row_label))+12<=gui_rate_x);assert(gui_rate_x+(int)row_width(strlen(gui_rate))==468);};
 for(unsigned v=0;v<18;++v){start(1,10,3);visible=1;voicing=v;octave_range=4;check(v);key(60,OP1F_DOWN);advance(1);check(v);voicing=(v+1)%18;check(v);chordiator_run(0,OP1F_RUN_STOP);check((v+1)%18);}
 start(0);
}
static void arp_tests(){
 // Actual encoder events: shift blue selects ARP, shift white has no action.
 start(1);visible=1;Op1fInput e={40,OP1F_TURN,0,1,0,0,1,1,nullptr,OP1F_KEY_THREAD};
 assert(chordiator_input(&e)&&arp_mode&&gate==80);e.key=2;assert(chordiator_input(&e)&&gate==80&&rate==10);e.key=1;e.shift=0;mode=29;assert(chordiator_input(&e)&&mode==30);e.key=0;e.shift=1;e.turn=-1;assert(chordiator_input(&e)&&!arp_mode&&mode==29);
 start(30);arp_mode=1;key(67,OP1F_DOWN);key(60,OP1F_DOWN);key(64,OP1F_DOWN);advance(1);key(67,OP1F_UP);key(60,OP1F_UP);key(64,OP1F_UP);advance(75);eq({67,60,64});clean();
 start(1);arp_mode=1;key(67,OP1F_DOWN);key(60,OP1F_DOWN);key(62,OP1F_DOWN);advance(1);key(62,OP1F_UP);advance(75);eq({60,62,67,60});key(60,OP1F_UP);key(67,OP1F_UP);advance(50);eq({60,62,67,60,67});clean();
 start(1);arp_mode=1;set_hold(1);key(60,OP1F_DOWN);key(64,OP1F_DOWN);key(67,OP1F_DOWN);key(60,OP1F_UP);key(64,OP1F_UP);key(67,OP1F_UP);advance(76);eq({60,64,67,60});set_hold(0);advance(75);clean();
 start(0,off_rate);arp_mode=1;key(60,OP1F_DOWN);key(64,OP1F_DOWN);key(71,OP1F_DOWN);advance(1);eq({60,64,71});advance(200);eq({60,64,71});key(64,OP1F_UP);advance(1);eq({60,64,71,60,71});key(60,OP1F_UP);key(71,OP1F_UP);advance(1);clean();
 start(1);key(60,OP1F_DOWN);advance(1);arp_mode=1;key(62,OP1F_DOWN);advance(75);eq({60,64,67,60});key(60,OP1F_UP);key(62,OP1F_UP);advance(50);eq({60,64,67,60,62});clean();
 // All 31 patterns with 18 voicings across single-note, irregular and wide sets.
 const unsigned char sets[][8]={{60},{67,60,64,71},{60,62,66,69},{0,127},{12,24,36,48,60,72,84,96},{127,115,103},{60,61,62,63,64,65,66,67}};
 const unsigned lens[]={1,4,4,2,8,3,8};
 for(unsigned k=0;k<7;++k)for(unsigned v=0;v<18;++v)for(unsigned md=0;md<31;++md)for(unsigned range=1;range<=4;++range){
   arp_mode=last_arp=1;last_count=lens[k];unsigned want=0;for(unsigned i=0;i<last_count;++i){last_notes[i]=sets[k][i];want|=1u<<pc(last_notes[i]);}unsigned r=arp_root(last_notes,last_count);octave_range=range;make_cycle(r,100,md,0,10,120,80,v);
   assert(pitch_count<=pitch_max&&step_count<=step_max);if(!pitch_count){assert(is_rootless(v));continue;}assert(step_count);
   unsigned mask=0;for(unsigned i=0;i<pitch_count;++i){assert(pitches[i]<128);mask|=1u<<pc(pitches[i]);for(unsigned j=0;j<i;++j)assert(pitches[i]!=pitches[j]);}
   assert(!(mask&~want));if(is_rootless(v))assert(!(mask&(1u<<pc(r))));else if(v!=16)assert(mask==want);
   for(unsigned i=0;i<step_count;++i){assert(steps[i].mask&&(steps[i].mask>>pitch_count)==0&&steps[i].offset<cycle_us);}
 }
 start(0);arp_mode=1;visible=1;key(60,OP1F_DOWN);key(64,OP1F_DOWN);key(67,OP1F_DOWN);key(71,OP1F_DOWN);Op1fFrame f={40,&op1f_card_chordiator,(void*)1,0};for(unsigned v=0;v<18;++v){voicing=v;row_label[0]=row_notes[0]=0;chordiator_frame(&f);assert(!strcmp(row_label,voicing_names[v]));assert(row_label_x>=gui_mode_x+(int)row_width(strlen(gui_mode))+12);assert(row_label_x+(int)row_width(strlen(row_label))+12<=gui_rate_x);assert(gui_rate_x+(int)row_width(strlen(gui_rate))==468);}
 start(0);
}
static void auto_tempo_tests(){
 start(1);visible=1;char label[32];bpm=0;setting_value(label,SET_TEMPO);assert(!strcmp(label,"AUTO"));
 Op1fInput e={40,OP1F_DOWN,57,0,0,0,0,1,nullptr,OP1F_KEY_THREAD};assert(chordiator_input(&e)&&menu_open);e.what=OP1F_TURN;e.key=3;e.turn=1;assert(menu_index==SET_TEMPO);e.what=OP1F_DOWN;e.key=57;assert(chordiator_input(&e)&&menu_edit);e.what=OP1F_TURN;e.key=3;assert(chordiator_input(&e)&&bpm==20);for(int i=20;i<300;++i)assert(chordiator_input(&e));assert(bpm==300);assert(chordiator_input(&e)&&bpm==300);setting_value(label,SET_TEMPO);assert(!strcmp(label,"300 BPM"));e.turn=-1;for(int i=300;i>=20;--i)assert(chordiator_input(&e));assert(bpm==0);assert(chordiator_input(&e)&&bpm==0);e.what=OP1F_DOWN;e.key=57;assert(chordiator_input(&e)&&!menu_edit);e.what=OP1F_TURN;e.key=3;e.turn=1;for(unsigned i=0;i<SET_EXIT;++i)assert(chordiator_input(&e));assert(menu_index==SET_EXIT);e.what=OP1F_DOWN;e.key=57;assert(chordiator_input(&e)&&!menu_open);e.what=OP1F_TURN;e.key=3;assert(chordiator_input(&e)&&bpm==0);e.shift=1;assert(chordiator_input(&e)&&hold_enabled);set_hold(0);
 // AUTO follows the pulse duration and changes only at riff boundaries.
 start(1);bpm=0;pulse_us=5000;key(60,OP1F_DOWN);advance(1);assert(interval_us==120000&&host_tempo==12500);pulse_us=10000;advance(1);assert(interval_us==120000);advance(40);assert(interval_us==240000&&host_tempo==6250);key(60,OP1F_UP);advance(100);clean();
 start(1);bpm=120;pulse_us=10000;key(60,OP1F_DOWN);advance(1);assert(interval_us==125000);key(60,OP1F_UP);advance(100);clean();
 start(0,off_rate);bpm=0;key(60,OP1F_DOWN);advance(1);eq({60,64,67});pulse_us=4000;advance(100);eq({60,64,67});key(60,OP1F_UP);advance(1);clean();pulse_us=5000;start(0);
}
static void menu_v20_tests(){
 start(1);visible=1;bpm=0;Op1fInput e={40,OP1F_DOWN,57,0,0,0,0,1,nullptr,OP1F_KEY_THREAD};
 auto press=[&](){e.what=OP1F_DOWN;e.key=57;e.shift=0;assert(chordiator_input(&e));};
 auto turn=[&](int d){e.what=OP1F_TURN;e.key=3;e.turn=d;e.shift=0;assert(chordiator_input(&e));};
 auto check=[&](){menu_labels.clear();thumb_y=-1;capture_menu=true;draw_settings((void*)1);capture_menu=false;assert(menu_labels.size()==5);for(unsigned i=0;i<5;++i)assert(menu_labels[i]==settings_names[menu_top+i]);assert(thumb_y==10+(int)((184-184*5/(SET_EXIT+1))*menu_top/(SET_EXIT+1-menu_rows)));};
 press();assert(menu_index==0&&menu_top==0);check();
 turn(1);press();assert(menu_index==SET_GATE&&menu_edit);for(int i=0;i<100;++i)turn(1);assert(gate==100);for(int i=0;i<110;++i)turn(-1);assert(gate==1);press();assert(!menu_edit);turn(1);
 for(unsigned i=2;i<=SET_EXIT;++i){assert(menu_index==i);check();if(i!=SET_EXIT)turn(1);}assert(menu_top==SET_EXIT+1-menu_rows);turn(1);check();
 for(unsigned i=SET_EXIT;i>0;--i){turn(-1);assert(menu_index==i-1);check();}assert(menu_top==0);turn(-1);assert(menu_index==0);for(unsigned i=0;i<SET_EXIT;++i)turn(1);press();assert(!menu_open);
 // The menu gate is used by existing playback calculation; the value is not a display-only setting.
 make_cycle(60,100,1,0,10,120,gate);assert(gate_us==1250);
 turn(1);assert(voicing==1);e.shift=1;e.key=1;assert(chordiator_input(&e)&&voicing==1);e.key=2;assert(chordiator_input(&e)&&gate==1);
 start(0);
}
static void gui_v22_tests(){
 Op1fFrame f={40,&op1f_card_chordiator,(void*)1,0};start(1,10,1);visible=1;capture_gui=true;
 auto frame=[&](){gui_title[0]=row_notes[0]=0;play_pixels=0;hold_label_seen=false;chordiator_frame(&f);assert(hold_label_seen&&hold_label_colour==hold_colour);};
 frame();assert(!strcmp(gui_title,"min")&&!row_notes[0]&&!play_pixels&&hold_colour!=red);
 key(60,OP1F_DOWN);advance(1);frame();assert(!strcmp(gui_title,"Cmin")&&!strcmp(row_notes,"C4 D#4 G4")&&play_pixels);
 key(60,OP1F_UP);advance(1);frame();assert(!strcmp(gui_title,"Cmin")&&play_pixels);advance(100);frame();assert(!strcmp(gui_title,"Cmin")&&!play_pixels);
 Op1fInput e={40,OP1F_TURN,0,1,0,0,0,1,nullptr,OP1F_KEY_THREAD};assert(chordiator_input(&e));frame();assert(!strcmp(gui_title,"7")&&!row_notes[0]);
 key(62,OP1F_DOWN);advance(1);frame();assert(!strcmp(gui_title,"D7"));set_hold(1);frame();assert(hold_colour==red&&play_pixels);e.shift=1;assert(chordiator_input(&e));frame();assert(!strcmp(gui_title,"ARP")&&!row_notes[0]);
 start(0,off_rate);visible=1;key(60,OP1F_DOWN);advance(1);frame();assert(play_pixels);key(60,OP1F_UP);advance(1);frame();assert(!play_pixels);
 // All mode/voicing/rate combinations checked for text and rectangle bounds, without audio state changes.
 start(0);visible=1;for(unsigned md=0;md<31;++md){mode=md;arp_mode=md==30;for(unsigned v=0;v<18;++v){voicing=v;for(int r=-1;r<19;++r){rate=r;unsigned before=rng;frame();assert(rng==before);assert(row_label_x>=gui_mode_x+(int)row_width(strlen(gui_mode))+12);assert(row_label_x+(int)row_width(strlen(row_label))+12<=gui_rate_x);}}}
 capture_gui=false;start(0);
}
static void strum_v23_tests(){
 const unsigned ids[]={11,12,23,31,32,33,34,35,36,37,38,39,40,41};
 const char* expected[]={"U","D","UD","DU","UUD","UDD","DDU","DUU","UUDD","DDUU","UUDUD","DDUDU","UUDDD","DUDD"};
 assert(mode_count==51);
 for(unsigned k=0;k<14;++k){
   unsigned md=ids[k],count=strlen(expected[k]);assert(!strcmp(strum_pattern(md),expected[k]));
   start(md);key(60,OP1F_DOWN);key(60,OP1F_UP);advance(200);
   assert(ons.size()==3*count&&offs.size()==ons.size());clean();
   for(unsigned j=0;j<count;++j){unsigned first=j*3;bool up=expected[k][j]=='U';assert(ons[first]==(up?60u:67u)&&ons[first+1]==64&&ons[first+2]==(up?67u:60u));assert(times[first]==times[0]+j*125000u);assert(times[first]<times[first+1]&&times[first+1]<times[first+2]);assert(offtimes[first]<offtimes[first+1]&&offtimes[first+1]<offtimes[first+2]);for(unsigned z=0;z<3;++z)assert(offtimes[first+z]-times[first+z]==100000);}
   for(unsigned v=0;v<18;++v)for(unsigned t=0;t<54;++t)for(unsigned r: {0u,60u,127u}){last_arp=0;swing=50;humanize=100;make_cycle(r,100,md,t,10,120,80,v);assert(step_count==pitch_count*count&&cycle_us>=count*interval_us);for(unsigned j=0;j<step_count;++j){assert(steps[j].offset<cycle_us);if(j)assert(steps[j].offset>=steps[j-1].offset);}}
   start(md);arp_mode=last_arp=1;last_count=28;for(unsigned i=0;i<28;++i)last_notes[i]=40+i;make_cycle(40,100,md,0,10,120,80);assert(pitch_count==28&&step_count==28*count);for(unsigned j=0;j<step_count;++j)assert(steps[j].offset<cycle_us);
   start(md);visible=1;capture_gui=true;Op1fFrame f={40,&op1f_card_chordiator,(void*)1,0};for(unsigned v=0;v<18;++v){voicing=v;for(int r=-1;r<19;++r){rate=r;chordiator_frame(&f);assert(!strcmp(gui_mode,"STRUM"));assert(row_label_x>=12+(int)mode_width(md)+12);assert(row_label_x+(int)text_width(voicing_names[v],2)+12<=gui_rate_x);}}capture_gui=false;
 }
 start(40);key(60,OP1F_DOWN);advance(1);unsigned period=cycle_us/pulse_us;assert(period==125);key(62,OP1F_DOWN);advance(period-1);assert(last_root==60&&ons.size()==15);advance(1);assert(last_root==62&&ons.size()==16);key(62,OP1F_UP);advance(period);assert(last_root==60&&ons.size()==31);key(60,OP1F_UP);advance(period+2);clean();
 start(40,off_rate);key(60,OP1F_DOWN);advance(1);eq({60,64,67});advance(200);eq({60,64,67});key(60,OP1F_UP);advance(1);clean();
 start(29);visible=1;Op1fInput e={40,OP1F_TURN,1,1,0,0,0,1,nullptr,OP1F_KEY_THREAD};assert(chordiator_input(&e)&&mode==31);for(unsigned i=31;i<41;++i)assert(chordiator_input(&e));assert(mode==41);assert(chordiator_input(&e)&&mode==42);e.turn=-1;assert(chordiator_input(&e)&&mode==41);for(unsigned i=41;i>31;--i)assert(chordiator_input(&e));assert(chordiator_input(&e)&&mode==29);start(0);
 puts("PASS: 14 strum patterns, full strokes, individual note-off, priority, OFF, 28-note ARP, encoder navigation and GUI bounds");
}
static void playback_tests(){
 start(40);visible=1;char label[32];setting_value(label,SET_PLAYBACK);assert(!strcmp(label,"REPEAT"));
 Op1fInput e={40,OP1F_DOWN,57,0,0,0,0,1,nullptr,OP1F_KEY_THREAD};assert(chordiator_input(&e)&&menu_open);e.what=OP1F_TURN;e.key=3;e.turn=1;for(unsigned i=0;i<SET_PLAYBACK;++i)assert(chordiator_input(&e));assert(menu_index==SET_PLAYBACK);e.what=OP1F_DOWN;e.key=57;assert(chordiator_input(&e)&&menu_edit);e.what=OP1F_TURN;e.key=3;e.turn=-1;assert(chordiator_input(&e)&&playback_once);setting_value(label,SET_PLAYBACK);assert(!strcmp(label,"ONCE"));e.turn=1;assert(chordiator_input(&e)&&!playback_once);e.turn=-1;assert(chordiator_input(&e)&&playback_once);e.what=OP1F_DOWN;e.key=57;assert(chordiator_input(&e)&&!menu_edit);e.what=OP1F_TURN;e.key=3;e.turn=1;assert(chordiator_input(&e)&&menu_index==SET_EXIT);e.what=OP1F_DOWN;e.key=57;assert(chordiator_input(&e)&&!menu_open);
 e.what=OP1F_TURN;e.key=2;e.turn=-1;for(int i=10;i>=0;--i)assert(chordiator_input(&e));assert(rate==off_rate&&playback_once);assert(chordiator_input(&e)&&rate==off_rate);e.turn=1;for(int i=0;i<19;++i){assert(chordiator_input(&e)&&rate==i);}assert(chordiator_input(&e)&&rate==18);
 for(unsigned a=0;a<2;++a)for(unsigned md=0;md<mode_count;++md){if(!a&&md==30)continue;for(int rt: {7,10})for(unsigned h=0;h<2;++h){
   start(md,rt);arp_mode=a;playback_once=1;set_hold(h);swing=40;humanize=80;voicing=3;key(60,OP1F_DOWN);if(a){key(64,OP1F_DOWN);key(67,OP1F_DOWN);}advance(1);unsigned expected=0;for(unsigned i=0;i<step_count;++i)for(unsigned j=0;j<pitch_count;++j)if(steps[i].mask&(1u<<j))++expected;assert(expected&&active);assert(interval_us==rates[rt].units*500000u/96);advance((cycle_us+ (is_strum(md)?gate_us:0))/pulse_us+2);assert(ons.size()==expected);clean();advance(200);assert(ons.size()==expected);key(60,OP1F_UP);if(a){key(64,OP1F_UP);key(67,OP1F_UP);}advance(5);assert(ons.size()==expected);clean();key(60,OP1F_DOWN);advance(1);assert(active);advance((cycle_us+ (is_strum(md)?gate_us:0))/pulse_us+2);clean();
 }}
 start(1);playback_once=1;key(60,OP1F_DOWN);advance(1);key(62,OP1F_DOWN);key(62,OP1F_UP);advance(150);eq({60,64,67,62,66,69});clean();key(60,OP1F_UP);advance(100);clean();
 start(3);playback_once=1;key(60,OP1F_DOWN);advance(1);key(60,OP1F_UP);key(60,OP1F_DOWN);advance(250);eq({60,64,67,64,60,60,64,67,64,60});clean();
 start(1);key(60,OP1F_DOWN);advance(1);playback_once=1;advance(75);eq({60,64,67});clean();playback_once=0;advance(1);assert(active);key(60,OP1F_UP);advance(100);clean();
 start(40,off_rate);playback_once=1;key(60,OP1F_DOWN);advance(200);eq({60,64,67});assert(active&&sustaining);key(60,OP1F_UP);advance(1);clean();
 start(40,off_rate);playback_once=1;set_hold(1);key(60,OP1F_DOWN);key(60,OP1F_UP);advance(200);eq({60,64,67});assert(active&&sustaining);set_hold(0);advance(1);clean();
 start(0);puts("PASS: SETTINGS PLAYBACK, all timed modes and both sources, HOLD, new tap, note values, transition, OFF");
}
static void piano_roll_tests(){
 const unsigned grid=OP1F_COLOUR(40,44,48),unused=OP1F_COLOUR(24,28,32);
 for(unsigned n=1;n<=pitch_max;++n){
   GuiFrame g={};g.n=n;g.has_note=true;g.count=1;g.total=1000;g.length=700;g.playing=true;g.elapsed=350;g.masks[0]=(1u<<n)-1;
   for(unsigned j=0;j<n;++j)g.notes[j]=80-j; // Unsorted by ascending pitch.
   roll_rects.clear();roll_labels.clear();capture_roll=true;gui_pattern((void*)1,g);capture_roll=false;
   unsigned guides=0,empty=0,bars=0,playheads=0;int min_y=1000,max_y=0,previous_y=-1;
   unsigned expected_lanes=n<5?5:n,lane=112/expected_lanes,bar=lane>8?lane-5:lane-1;
   std::vector<int> active_guides;
   for(auto r:roll_rects){
     assert(r.x>=20&&r.x+r.w<=461&&r.y>=54&&r.y+r.h<=174);
     if(r.colour==grid||r.colour==unused){assert(r.w==440&&r.h==1&&r.y>=58&&r.y<170);++guides;if(r.colour==unused)++empty;else active_guides.push_back(r.y);}
     else if(r.colour==roll_active){assert(r.h==(int)bar&&r.y>=58&&r.y+r.h<=170);assert(r.y>previous_y);previous_y=r.y;assert(r.y<=active_guides[bars]&&r.y+r.h>active_guides[bars]);++bars;if(r.y<min_y)min_y=r.y;if(r.y+r.h>max_y)max_y=r.y+r.h;}
     else if(r.colour==white){assert(r.y==54&&r.h==120&&r.w==2);++playheads;}else assert(false);
   }
   assert(guides==expected_lanes&&empty==expected_lanes-n&&bars==n&&playheads==1);
   assert(abs(min_y+max_y-228)<=2);if(n<=5)assert(bar==17);
   assert(roll_labels.size()==(bar>=7?n:0));
   for(unsigned j=0;j<roll_labels.size();++j){auto label=roll_labels[j];char name[8];note_name(name,g.notes[j]);assert(label.value==name&&label.colour==roll_ink);bool inside=false;for(auto r:roll_rects)if(r.colour==roll_active&&label.x>=r.x&&label.x+label.w<=r.x+r.w&&label.y>=r.y&&label.y+label.h<=r.y+r.h)inside=true;assert(inside);}
   g.elapsed=800;roll_rects.clear();roll_labels.clear();capture_roll=true;gui_pattern((void*)1,g);capture_roll=false;
   unsigned dark=0;for(auto r:roll_rects)if(r.colour==roll_green)++dark;assert(dark==n);

 }
 // Narrow bars fall back to small text or no text, and dummy preview is not labeled.
 GuiFrame small={};small.n=1;small.notes[0]=1;small.count=1;small.masks[0]=1;small.total=440;small.length=25;small.has_note=true;
 auto draw_small=[&](){roll_rects.clear();roll_labels.clear();capture_roll=true;gui_pattern((void*)1,small);capture_roll=false;};
 draw_small();assert(roll_labels.empty());small.length=30;draw_small();assert(roll_labels.size()==1&&roll_labels[0].value=="C#-1"&&roll_labels[0].h==7);small.length=60;draw_small();assert(roll_labels.size()==1&&roll_labels[0].h==14);small.has_note=false;draw_small();assert(roll_labels.empty());
 // Verify actual snapshots from both sources, idle/active and every mode.
 for(unsigned a=0;a<2;++a)for(unsigned md=0;md<mode_count;++md){if(!a&&md==30)continue;
   start(md,10,1);arp_mode=a;visible=1;key(60,OP1F_DOWN);advance(1);GuiFrame g;gui_snapshot(g);assert(g.n);
   unsigned n=g.n;roll_rects.clear();roll_labels.clear();capture_roll=true;gui_pattern((void*)1,g);capture_roll=false;
   unsigned guides=0;for(auto r:roll_rects)if(r.colour==grid||r.colour==unused)++guides;assert(guides==(n<5?5:n));
 }
 start(0);puts("PASS: centered piano roll, five guides minimum, 1-28 notes, pitch order, all modes and both sources, full-height playhead");
}
static void jazz_meter_ring_tests(){
 // The SHIFT state comes from the actual frame, not from an encoder event.
 start(1);visible=1;Op1fFrame f={40,&op1f_card_chordiator,(void*)1,0};
 chordiator_frame(&f);assert(!strcmp(gui_rate,"1/16"));f.shift=1;chordiator_frame(&f);assert(!strcmp(gui_rate,"FREE"));
 Op1fInput e={40,OP1F_TURN,2,1,0,0,1,1,nullptr,OP1F_KEY_THREAD};
 for(unsigned i=1;i<meter_count;++i){assert(chordiator_input(&e)&&meter==(int)i&&rate==10);chordiator_frame(&f);assert(!strcmp(gui_rate,meters[i].name));}
 assert(chordiator_input(&e)&&meter==(int)meter_count-1);f.shift=0;chordiator_frame(&f);assert(!strcmp(gui_rate,"1/16"));
 e.key=1;for(int i=30;i<200;i+=5)assert(chordiator_input(&e));assert(multi_pause==200&&mode==1);assert(chordiator_input(&e)&&multi_pause==200);e.turn=-1;for(int i=200;i>0;i-=5)assert(chordiator_input(&e));assert(multi_pause==0&&mode==1);assert(chordiator_input(&e)&&multi_pause==0);
 char value[32];setting_value(value,SET_PAUSE);assert(!strcmp(value,"0 ms"));setting_value(value,SET_METER);assert(!strcmp(value,"12/8"));
 // All old modes and all nine new modes, both sources, every time signature and rate.
 unsigned checks=0;
 for(unsigned a=0;a<2;++a){start(0);last_arp=a;last_count=28;for(unsigned i=0;i<28;++i)last_notes[i]=40+i;strum_delay=50;multi_pause=200;swing=50;humanize=100;
 for(unsigned mt=0;mt<meter_count;++mt)for(unsigned rt=0;rt<19;++rt)for(unsigned md=0;md<mode_count;++md){if(!a&&md==30)continue;meter=mt;make_cycle(60,100,md,0,rt,120,100,0);assert(pitch_count&&step_count&&step_count<=step_max);assert(cycle_us&&cycle_us<0x80000000u);
 unsigned em=effective_meter(md,mt),expected_bar=500000u*meters[em].beats*meters[em].unit/96;
 if(mt||is_jazz(md)){assert(cycle_bar_us==expected_bar);if(!is_strum(md))assert(cycle_us%expected_bar==0);}else assert(!cycle_bar_us);
 if(is_jazz(md))assert(cycle_us==expected_bar);
 for(unsigned i=0;i<step_count;++i){assert(steps[i].mask&&(steps[i].mask>>pitch_count)==0&&steps[i].offset<cycle_us);if(i)assert(steps[i].offset>=steps[i-1].offset);}
 if(is_strum(md)){unsigned count=stroke_count(md);assert(step_count==pitch_count*count);for(unsigned k=0;k<count;++k){unsigned first=k*pitch_count,last=first+pitch_count-1;for(unsigned i=first+1;i<=last;++i)assert(steps[i].offset-steps[i-1].offset>=50000);if(k+1<count)assert(steps[last+1].offset-steps[last].offset>=200000);}
 assert(cycle_us==count*stroke_stride);}
 ++checks;
 }}
 // Free mode still keeps the classic natural riff length; explicit 4/4 waits until the bar boundary.
 start(1);make_cycle(60,100,1,0,10,120,80);assert(cycle_us==375000);meter=3;make_cycle(60,100,1,0,10,120,80);assert(cycle_us==2000000);meter=2;make_cycle(60,100,1,0,10,120,80);assert(cycle_us==1500000);
 // The jazz rhythms have distinct, verifiable note-event schedules.
 start(42,7);make_cycle(60,100,42,0,7,120,80);assert(step_count==8&&steps[1].offset==332500&&steps[2].offset==500000&&cycle_us==2000000);
 start(43,7);make_cycle(60,100,43,0,7,120,80);assert(step_count==3&&steps[0].mask==7&&steps[1].offset==750000&&steps[2].offset==1500000);
 start(44,7);make_cycle(60,100,44,0,7,120,80);assert(step_count==4&&steps[1].offset==500000&&pitches[0]==48&&pitches[1]==52&&pitches[2]==55);
 start(45,7);make_cycle(60,100,45,0,7,120,80);assert(cycle_us==1500000&&step_count==3&&steps[0].mask==1&&steps[1].mask==6&&steps[2].offset==1000000);
 start(45,7);meter=10;make_cycle(60,100,45,0,7,120,80);assert(cycle_us==1500000&&step_count==2&&steps[1].offset==750000);
 // Equal sounding durations use actual quantised Note ON times, not a common end.
 pulse_us=5208;start(11,10);gate=100;key(60,OP1F_DOWN);key(60,OP1F_UP);advance(200);clean();assert(ons.size()==3&&offs.size()==3);unsigned dur=offtimes[0]-times[0];assert(dur>=125000&&dur<125000+pulse_us);for(unsigned i=0;i<3;++i){assert(offs[i]==ons[i]&&offtimes[i]-times[i]==dur);if(i)assert(offtimes[i]>offtimes[i-1]);}
 // Additional multi-strum pause changes the actual stroke period, and single strokes do not use it.
 pulse_us=5000;start(23);multi_pause=0;make_cycle(60,100,23,0,10,120,80);assert(steps[3].offset==125000);multi_pause=200;make_cycle(60,100,23,0,10,120,80);assert(steps[3].offset==224000);make_cycle(60,100,11,0,10,120,80);assert(stroke_stride==125000);
 // Five strokes span bar boundaries without padding; each stroke is one quarter.
 pulse_us=1000;start(40,4);bpm=300;meter=3;gate=80;key(60,OP1F_DOWN);advance(2401);
 assert(interval_us==200000 && cycle_us==1000000);assert(ons.size()>=36);
 for(unsigned k=0;k<12;++k)assert(times[k*3]==times[0]+k*200000);
 key(60,OP1F_UP);advance(2000);clean();pulse_us=5000;
 // All shifted/unshifted bottom layouts, including the longest mode/voicing labels.
 start(0);visible=1;capture_gui=true;for(unsigned md=0;md<mode_count;++md){mode=md;arp_mode=md==30;for(unsigned v=0;v<18;++v){voicing=v;for(unsigned mt=0;mt<meter_count;++mt){meter=mt;f.shift=1;unsigned old=rng;chordiator_frame(&f);assert(rng==old&&!strcmp(gui_rate,meters[mt].name));assert(row_label_x>=12+(int)mode_width(md)+12);assert(row_label_x+(int)text_width(voicing_names[v],2)+12<=gui_rate_x);}f.shift=0;for(int rt=-1;rt<19;++rt){rate=rt;chordiator_frame(&f);assert(row_label_x>=12+(int)mode_width(md)+12);assert(row_label_x+(int)text_width(voicing_names[v],2)+12<=gui_rate_x);}}}
 capture_gui=false;start(0);printf("PASS: jazz, meter, ring, pause, SHIFT display, %u mode/meter/rate/source combinations\n",checks);
}
int main(){jazz_meter_ring_tests();piano_roll_tests();playback_tests();strum_v23_tests();gui_v22_tests();menu_v20_tests();auto_tempo_tests();arp_tests();voicing_label_test();extended();rootless_test();hold_test();voice_test();priority();off();ping();timing();test_mode(0,{62,66,69});test_mode(3,{62,66,69,66,62});test_mode(5,{62,66,69,69,66,62});test_mode(9,{62,69,66});test_mode(10,{66,62,69});test_mode(11,{62,66,69});test_mode(12,{69,66,62});test_mode(16,{50,57,62,66});test_mode(18,{50,62,57,66});test_mode(19,{50,57,62,66,62,57});test_mode(20,{50,66,57,62});test_mode(21,{50,66,57,62});for(unsigned t=0;t<54;t++)for(unsigned m=0;m<30;m++)for(unsigned n=0;n<128;n++){make_cycle(n,100,m,t,10,120,80);assert(step_count&&step_count<=step_max&&pitch_count&&pitch_count<=pitch_max);for(unsigned i=0;i<pitch_count;i++)assert(pitches[i]<128);for(unsigned i=0;i<step_count;i++)assert(steps[i].mask && (steps[i].mask>>pitch_count)==0 && steps[i].offset<cycle_us);}for(unsigned rt=0;rt<19;rt++)for(unsigned tempo=20;tempo<=300;tempo++){make_cycle(62,100,1,0,rt,tempo,80);unsigned expected=(unsigned)(60000000ull*rates[rt].units/(tempo*96u));assert(interval_us<=expected&&expected-interval_us<=4);}puts("PASS: HOLD latch, encoder mapping, four ping-pong patterns, priority, OFF, tick timing, overlap, cleanup, patterns and all legacy voicings and new voicing/mode/range boundary combinations");}
