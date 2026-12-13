#include "build_r6e_card.h"
#include "chords.h"
extern "C" const Op1fCard op1f_card_chordiator OP1F_NAMED("op1f_card_chordiator");
static const char* const modes[]={"CHORD","UP","DOWN","UP/DOWN","DOWN/UP","UP/DOWN 2","DOWN/UP 2","RANDOM","SHUFFLE","OUTSIDE IN","INSIDE OUT","STRUM","STRUM","ROLL UP","ROLL DOWN","ALTERNATE","PICK ASC","PICK DESC","TRAVIS","CLASSICAL","ALT BASS","PINCH","PICK RANDOM","STRUM","BASS + CHORD","WALTZ","POLKA","TREMOLO","OCTAVE UP","OCTAVE DOWN","AS PLAYED","STRUM","STRUM","STRUM","STRUM","STRUM","STRUM","STRUM","STRUM","STRUM","STRUM","STRUM","JAZZ SWING","JAZZ COMP","JAZZ WALK","JAZZ WALTZ","JAZZ BEBOP","JAZZ BOSSA","JAZZ LATIN","JAZZ BROKEN","JAZZ RANDOM"};
static const unsigned mode_count=sizeof(modes)/sizeof(modes[0]);
// U = low to high, D = high to low (same convention as previous STRUM UP/DOWN).
static const char* strum_pattern(unsigned md){switch(md){case 11:return "U";case 12:return "D";case 23:return "UD";case 31:return "DU";case 32:return "UUD";case 33:return "UDD";case 34:return "DDU";case 35:return "DUU";case 36:return "UUDD";case 37:return "DDUU";case 38:return "UUDUD";case 39:return "DDUDU";case 40:return "UUDDD";case 41:return "DUDD";default:return 0;}}
static unsigned stroke_count(unsigned md){const char* p=strum_pattern(md);unsigned n=0;if(p)while(p[n])++n;return n;}
static bool is_strum(unsigned md){return strum_pattern(md)!=0;}
// Units of a quarter note, in 96ths. Normal, triplet, dotted for each denominator.
struct Rate {const char* name; unsigned units;};
static const Rate rates[]={{"1/1",384},{"1/2",192},{"1/2T",128},{"1/2D",288},{"1/4",96},{"1/4T",64},{"1/4D",144},{"1/8",48},{"1/8T",32},{"1/8D",72},{"1/16",24},{"1/16T",16},{"1/16D",36},{"1/32",12},{"1/32T",8},{"1/32D",18},{"1/64",6},{"1/64T",4},{"1/64D",9}};
static volatile int type=0,mode=0,rate=10,bpm=0,gate=80,voicing=0;
struct Meter {const char* name; unsigned beats,unit;};
// unit is the denominator's note duration in 96 PPQN ticks.
static const Meter meters[]={{"FREE",0,0},{"2/4",2,96},{"3/4",3,96},{"4/4",4,96},{"5/4",5,96},{"6/4",6,96},{"7/4",7,96},{"2/8",2,48},{"3/8",3,48},{"5/8",5,48},{"6/8",6,48},{"7/8",7,48},{"9/8",9,48},{"11/8",11,48},{"12/8",12,48}};
static const unsigned meter_count=sizeof(meters)/sizeof(meters[0]);
static volatile int meter=0,multi_pause=30;
static unsigned cycle_meter,cycle_bar_us,cycle_pause,stroke_stride;
static bool is_jazz(unsigned md){return md>=42&&md<mode_count;}
static const char* const voicing_names[]={"ORIGINAL","4 VOICES","5 VOICES","6 VOICES","ROOTLESS","ROOTLESS 4","ROOTLESS 5","ROOTLESS 6","CLOSE","OPEN","DROP 2","DROP 3","INV 1","INV 2","INV 3","OCTAVE BASS","SHELL","ROOTLESS SHELL"};
static unsigned last_voicing;
static volatile unsigned arp_mode; static unsigned last_arp;
static volatile int swing=0,humanize=0,strum_delay=12,octave_range=1,accent=0,velocity_setting=0;
static unsigned cycle_swing,cycle_human,cycle_strum,cycle_range=1,cycle_accent,cycle_velocity_setting,last_range=1;
static volatile unsigned playback_once=0; // REPEAT default
static unsigned swing_phase,menu_open,menu_index,menu_edit,menu_top;
static const unsigned pitch_max=28, step_max=192;
static bool is_rootless(unsigned vc){return (vc>=4&&vc<=7)||vc==17;}
static volatile unsigned visible, running, active, last_root=62, last_type=0;
static unsigned stood;
static int clamp(int x,int a,int b){return x<a?a:x>b?b:x;}
static unsigned divide(unsigned a,unsigned b){unsigned q=0,r=0;for(unsigned i=32;i;){--i;r=(r<<1)|((a>>i)&1u);if(r>=b){r-=b;q|=1u<<i;}}return q;}
static unsigned pc(unsigned n){while(n>=12)n-=12;return n;}
static char* add(char* p,const char* s){while(*s)*p++=*s++;*p=0;return p;}
static char* num(char* p,unsigned n){unsigned h=0,t=0;while(n>=100){n-=100;++h;}while(n>=10){n-=10;++t;}if(h)*p++='0'+h;if(h||t)*p++='0'+t;*p++='0'+n;*p=0;return p;}
static char* note_name(char* p,unsigned n){p=add(p,names[pc(n)]);unsigned o=divide(n,12);return o?num(p,o-1):add(p,"-1");}
static unsigned rng=0x9e3779b9u;
static unsigned random_index(unsigned n){rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;return divide((rng&65535u)*n,65536u);}
// Last held key wins at cycle boundaries. Keep the latest tap separately for one-shot playback.
// Key identity is independent of octave changes.
static unsigned root, velocity, serial;
// UI only: a new type/mode selection waits for a new key before showing a root.
static unsigned ui_clear_serial;
// HOLD is an optional root latch. All state below is protected by op1f_mask.
static volatile unsigned hold_enabled;
static unsigned latch_valid, latch_root, latch_vel;
static unsigned char held[152], held_vel[152], order[152]; static unsigned held_count;
static unsigned snapshot_root,snapshot_vel,snapshot_serial,snapshot_pressed,snapshot_tap_root,snapshot_tap_vel;
// Raw keyboard order, independent of voice allocation. A latch remembers the
// full most recent pressed set, not just its last note.
static unsigned char tap_notes[pitch_max],snapshot_notes[pitch_max],last_notes[pitch_max];
static unsigned tap_count,snapshot_count,last_count;
static unsigned capture_held(unsigned char* dest){unsigned n=0,seen[4]={0,0,0,0};for(unsigned i=0;i<held_count&&n<pitch_max;++i){unsigned k=held[order[i]]-1,bit=1u<<(k&31);if(!(seen[k>>5]&bit)){seen[k>>5]|=bit;dest[n++]=(unsigned char)k;}}return n;}
static bool same_notes(){if(snapshot_count!=last_count)return false;for(unsigned i=0;i<snapshot_count;++i)if(snapshot_notes[i]!=last_notes[i])return false;return true;}
static void save_source(){last_arp=arp_mode;last_count=last_arp?snapshot_count:0;for(unsigned i=0;i<last_count;++i)last_notes[i]=snapshot_notes[i];}

static void latch_from_held(){
 if(hold_enabled&&held_count){unsigned id=order[held_count-1];latch_root=held[id]-1;latch_vel=held_vel[id];latch_valid=1;}
}
static void set_hold(unsigned on){
 unsigned m=op1f_mask();
 if(on!=hold_enabled){hold_enabled=on;latch_valid=0;if(on){if(held_count)latch_from_held();else if(active&&serial){latch_root=last_root;latch_vel=velocity;latch_valid=1;}}}
 op1f_unmask(m);
}
static int identity(const Op1fKey* e){if(e->from==OP1F_FROM_KEYS&&e->key>=0&&e->key<24)return e->key;if(e->from==OP1F_FROM_MIDI&&e->key>=-53&&e->key<=74)return e->key+77;return -1;}
static void remove_order(unsigned id){for(unsigned i=0;i<held_count;++i)if(order[i]==id){for(unsigned j=i+1;j<held_count;++j)order[j-1]=order[j];--held_count;break;}}
extern "C" int chordiator_key(const Op1fKey* e) OP1F_NAMED("chordiator_key");
extern "C" int chordiator_key(const Op1fKey* e){
 if(e->bytes<32||e->host!=0)return 0;
 int id=identity(e);if(id<0)return 0;
 unsigned m=op1f_mask();
 if(e->what==OP1F_DOWN&&e->note<128&&e->velocity){remove_order(id);held[id]=(unsigned char)(e->note+1);order[held_count++]=(unsigned char)id;held_vel[id]=(unsigned char)e->velocity;root=e->note;velocity=e->velocity;++serial;tap_count=capture_held(tap_notes);}
 else if(e->what==OP1F_UP||(e->what==OP1F_DOWN&&!e->velocity)){held[id]=0;remove_order(id);}
 latch_from_held();
 op1f_unmask(m);return 1;
}
static void snapshot(bool once){
 unsigned m=op1f_mask();snapshot_tap_root=root;snapshot_tap_vel=velocity;snapshot_serial=serial;
 snapshot_pressed=held_count!=0;snapshot_root=root;snapshot_vel=velocity;
 snapshot_count=capture_held(snapshot_notes);
 if(!snapshot_count){snapshot_count=tap_count;for(unsigned i=0;i<tap_count;++i)snapshot_notes[i]=tap_notes[i];}
 if(held_count){unsigned id=order[held_count-1];snapshot_root=held[id]-1;snapshot_vel=held_vel[id];}
 else if(hold_enabled&&latch_valid){snapshot_pressed=1;snapshot_root=latch_root;snapshot_vel=latch_vel;}
 if(once){snapshot_count=tap_count;for(unsigned i=0;i<tap_count;++i)snapshot_notes[i]=tap_notes[i];}
 op1f_unmask(m);
}
// Each cycle consists of groups of note indices. Chord/pinch can begin several notes together.
struct Step {unsigned mask;unsigned offset;};
static Step steps[step_max];static unsigned pitches[pitch_max], pitch_count, step_count, index_step;
static unsigned cycle_us, interval_us, gate_us, epoch, current_serial, playing_mode, cycle_vel;
static const int off_rate=-1;
static unsigned sustaining, tick_us, tick_time;
static volatile unsigned host_tempo=12000; // hundredths of BPM, last valid host tick
static unsigned char sounding[128];static unsigned off_at[128];
static bool due(unsigned now,unsigned at){return (int)(now-at)>=0;}
static void end_note(unsigned n){if(sounding[n]){op1f_note_off(&op1f_card_chordiator,n,0);sounding[n]=0;}}
static void all_off(){for(unsigned i=0;i<128;++i)end_note(i);}
static void expire(unsigned now){for(unsigned i=0;i<128;++i)if(sounding[i]&&due(now,off_at[i]))end_note(i);}
static void push(unsigned mask,unsigned offset){if(step_count<step_max){steps[step_count].mask=mask;steps[step_count].offset=offset;++step_count;}}
static void one(unsigned i){push(1u<<i,step_count*interval_us);}
static void asc(){for(unsigned i=0;i<pitch_count;++i)one(i);}
static void desc(){for(unsigned i=pitch_count;i;--i)one(i-1);}
static void shuffle(bool replace){unsigned a[pitch_max];for(unsigned i=0;i<pitch_count;++i)a[i]=i;for(unsigned i=0;i<pitch_count;++i){unsigned j=replace?random_index(pitch_count):i+random_index(pitch_count-i);one(a[j]);if(!replace){a[j]=a[i];}}}
// Signed relative offsets allow bass notes below the trigger without underflow.
// Shift the complete voicing by octaves at MIDI boundaries, never omit a chord tone.
static void append_offset(int* a,unsigned& n,int v){for(unsigned i=0;i<n;++i)if(a[i]==v)return;if(n<pitch_max)a[n++]=v;}
static unsigned build_pitches(unsigned r,unsigned t,unsigned md,unsigned vc,unsigned* out,unsigned range=1){
 int a[pitch_max];unsigned n=0;const Chord& ch=chords[t];
 if(vc>=8){
   for(unsigned i=0;i<ch.n;++i){int v=ch.steps[i];if(vc==8)v=pc(v);if(vc==16||vc==17){unsigned c=pc(v);if(c==0&&vc==17)continue;if(c==6||c==7||c==8)continue;if(c!=0&&c!=2&&c!=3&&c!=4&&c!=5&&c!=9&&c!=10&&c!=11)continue;if(v>=12)continue;}append_offset(a,n,v);}
   if(!n)for(unsigned i=1;i<ch.n;++i)append_offset(a,n,ch.steps[i]);
   if(vc==16&&n==1&&ch.n>1)append_offset(a,n,ch.steps[1]);
   for(unsigned i=1;i<n;++i){int v=a[i];unsigned j=i;while(j&&a[j-1]>v){a[j]=a[j-1];--j;}a[j]=v;}
   if(vc==9){for(unsigned i=1;i<n;i+=2)a[i]+=12;}
   if(vc==10&&n>=2)a[n-2]-=12;
   if(vc==11&&n>=3)a[n-3]-=12;
   if(vc>=12&&vc<=14){unsigned inv=vc-11;if(n)while(inv>=n)inv-=n;for(unsigned i=0;i<inv;++i){int v=a[0];for(unsigned j=1;j<n;++j)a[j-1]=a[j];while(v<=a[n-2])v+=12;a[n-1]=v;}}
   if(vc==15)append_offset(a,n,-12);
 }else if(is_rootless(vc)){
   // Keep all non-root chord members, never duplicate the root at any octave.
   for(unsigned i=0;i<ch.n;++i)if(pc(ch.steps[i])!=0)append_offset(a,n,ch.steps[i]);
   unsigned target=vc==4?n:vc-1;
   // Fill with octave doublings of chord members only. Original notes stay intact.
   for(int octave=12;n<target&&octave<=60;octave+=12){
     for(unsigned i=0;i<ch.n&&n<target;++i)if(pc(ch.steps[i])!=0)append_offset(a,n,(int)ch.steps[i]-octave);
     for(unsigned i=0;i<ch.n&&n<target;++i)if(pc(ch.steps[i])!=0)append_offset(a,n,(int)ch.steps[i]+octave);
   }
 }else if(vc&&ch.n==3){
   int third=ch.steps[1],fifth=ch.steps[2];
   append_offset(a,n,-12);
   if(vc==2)append_offset(a,n,third-12);
   append_offset(a,n,fifth-12);append_offset(a,n,0);append_offset(a,n,third);
   if(vc==3){append_offset(a,n,fifth);append_offset(a,n,12);}
 }else if(!vc&&md>=16&&md<=22){
   // ORIGINAL keeps the existing guitar-picking voicing.
   int fifth=0;for(unsigned i=1;i<ch.n;++i)if(ch.steps[i]==7||ch.steps[i]==6||ch.steps[i]==8){fifth=ch.steps[i];break;}
   append_offset(a,n,-12);if(fifth)append_offset(a,n,fifth-12);append_offset(a,n,0);
   for(unsigned i=1;i<ch.n;++i)if((int)ch.steps[i]!=fifth)append_offset(a,n,ch.steps[i]);
   if(n<4&&fifth)append_offset(a,n,fifth);
 }else{
   for(unsigned i=0;i<ch.n;++i)append_offset(a,n,ch.steps[i]);
   if(vc){
     unsigned target=vc+3;
     // Larger chords stay complete: VOICES is a minimum, not a limit.
     if(n<target)append_offset(a,n,-12);
     int fifth=0;for(unsigned i=1;i<ch.n;++i)if(ch.steps[i]==7||ch.steps[i]==6||ch.steps[i]==8){fifth=ch.steps[i];break;}
     if(n<target&&fifth)append_offset(a,n,fifth-12);
     if(n<target)append_offset(a,n,12);
     if(n<target&&fifth)append_offset(a,n,fifth+12);
     for(unsigned i=1;i<ch.n&&n<target;++i)append_offset(a,n,ch.steps[i]-12);
     for(unsigned i=0;i<ch.n&&n<target;++i)append_offset(a,n,ch.steps[i]+24);
   }
 }
 if(md==28||md==29){if(range<2)range=2;}
 if(md!=0&&!is_strum(md)&&md!=24&&md!=25&&md!=26){unsigned base_n=n;for(unsigned o=1;o<range;++o)for(unsigned i=0;i<base_n;++i)append_offset(a,n,a[i]+12*(int)o);}
 for(unsigned i=1;i<n;++i){int v=a[i];unsigned j=i;while(j&&a[j-1]>v){a[j]=a[j-1];--j;}a[j]=v;}
 if(!n)return 0;
 int base=(int)r;while(base+a[0]<0)base+=12;while(base+a[n-1]>127)base-=12;
 for(unsigned i=0;i<n;++i)out[i]=(unsigned)(base+a[i]);
 return n;
}
// ARP voicings derive exclusively from pitch classes actually played.
static void sort_offsets(int* a,unsigned n){for(unsigned i=1;i<n;++i){int v=a[i];unsigned j=i;while(j&&a[j-1]>v){a[j]=a[j-1];--j;}a[j]=v;}}
static unsigned arp_root(const unsigned char* notes,unsigned n){
 if(!n)return 60;
 unsigned bass=notes[0],mask=0;for(unsigned i=0;i<n;++i){if(notes[i]<bass)bass=notes[i];mask|=1u<<pc(notes[i]);}
 for(unsigned k=0;k<12;++k){unsigned r=pc(bass+k);unsigned rel=((mask>>r)|(mask<<(12-r)))&4095u;for(unsigned t=0;t<chord_count;++t)if(chords[t].mask==rel)return bass+k;}
 return bass;
}
static unsigned build_arp(const unsigned char* src,unsigned count,unsigned md,unsigned vc,unsigned* out,unsigned range){
 if(!count)return 0;
 unsigned r=arp_root(src,count),rootpc=pc(r);int a[pitch_max],original[pitch_max];unsigned n=0;
 for(unsigned i=0;i<count;++i){unsigned k=src[i],c=pc(k+12-rootpc);if(is_rootless(vc)&&c==0)continue;
   if(vc==16||vc==17){if(c==6||c==7||c==8)continue;}
   append_offset(a,n,(vc==8||vc==16||vc==17)?(int)r+(int)c:(int)k);
 }
 // Shell of an unusual set keeps available non-root voices rather than inventing thirds/sevenths.
 if(!n&&(vc==16||vc==17))for(unsigned i=0;i<count;++i)if(!is_rootless(vc)||pc(src[i])!=rootpc)append_offset(a,n,src[i]);
 if(!n)return 0;
 sort_offsets(a,n);
 if(vc==9)for(unsigned i=1;i<n;i+=2)a[i]+=12;
 if(vc==10&&n>=2)a[n-2]-=12;
 if(vc==11&&n>=3)a[n-3]-=12;
 if(vc>=12&&vc<=14&&n>1){unsigned inv=vc-11;while(inv>=n)inv-=n;for(unsigned i=0;i<inv;++i){int v=a[0];for(unsigned j=1;j<n;++j)a[j-1]=a[j];while(v<=a[n-2])v+=12;a[n-1]=v;}}
 if(vc==15){int bass=(int)r-12;while(bass<0)bass+=12;append_offset(a,n,bass);}
 unsigned target=(vc>=1&&vc<=3)?vc+3:(vc>=5&&vc<=7)?vc-1:0;
 unsigned base=n;for(unsigned i=0;i<base;++i)original[i]=a[i];
 for(int o=12;n<target&&o<=120;o+=12){for(unsigned i=0;i<base&&n<target;++i){int k=original[i]-o;if(k>=0)append_offset(a,n,k);}for(unsigned i=0;i<base&&n<target;++i){int k=original[i]+o;if(k<=127)append_offset(a,n,k);}}
 // Fold only transformed pitches outside the MIDI range; don't transpose the input set.
 for(unsigned i=0;i<n;++i){while(a[i]<0)a[i]+=12;while(a[i]>127)a[i]-=12;}
 base=n;n=0;for(unsigned i=0;i<base;++i)original[i]=a[i];for(unsigned i=0;i<base;++i)append_offset(a,n,original[i]);
 if(md==28||md==29){if(range<2)range=2;}
 if(md!=0&&!is_strum(md)&&md!=24&&md!=25&&md!=26){base=n;for(unsigned o=1;o<range;++o)for(unsigned i=0;i<base;++i){int k=a[i]+12*(int)o;if(k<=127)append_offset(a,n,k);}}
 sort_offsets(a,n);for(unsigned i=0;i<n;++i)out[i]=(unsigned)a[i];
 // AS PLAYED: original exact note order first, then transformed/octave copies
 // in the source pitch-class order. Each output pitch is used once.
 if(md==30){unsigned ordered[pitch_max],used=0,m=0;if(!vc)for(unsigned i=0;i<count;++i)for(unsigned j=0;j<n;++j)if(out[j]==src[i]&&!(m&(1u<<j))){ordered[used++]=out[j];m|=1u<<j;}
 for(unsigned i=0;i<count;++i)for(unsigned j=0;j<n;++j)if(pc(out[j])==pc(src[i])&&!(m&(1u<<j))){ordered[used++]=out[j];m|=1u<<j;}
 for(unsigned j=0;j<n;++j)if(!(m&(1u<<j)))ordered[used++]=out[j];
 for(unsigned i=0;i<n;++i)out[i]=ordered[i];}
 return n;
}
static void make_pitches(unsigned r,unsigned t,unsigned md,unsigned vc){pitch_count=last_arp?build_arp(last_notes,last_count,md,vc,pitches,cycle_range):build_pitches(r,t,md,vc,pitches,cycle_range);}
// All scheduling arithmetic stays in 32-bit integers; no target division helpers.
static unsigned remainder(unsigned a,unsigned b){return a-divide(a,b)*b;}
static unsigned max_u(unsigned a,unsigned b){return a>b?a:b;}
static unsigned bar_round(unsigned time,unsigned bar){return bar?divide(time+bar-1,bar)*bar:time;}
static unsigned effective_meter(unsigned md,unsigned selected){return selected?selected:(md==45?2:3);}
// Simple chord-tone jazz patterns. The selected note value is the grid;
// beat/eighth patterns are sampled on that grid.
static unsigned jazz_mask(unsigned md,unsigned slot,unsigned units,unsigned n,unsigned mt,bool live_random){
 if(!n)return 0;
 unsigned all=(1u<<n)-1,upper=all&~1u;if(!upper)upper=1;
 unsigned at=slot*units,prev=slot?(slot-1)*units:0;
 unsigned beat_unit=meters[mt].unit;
 // Compound 6/8,9/8,12/8 group three eighths to a main beat.
 if(beat_unit==48&&(meters[mt].beats==6||meters[mt].beats==9||meters[mt].beats==12))beat_unit=144;
 unsigned beat=divide(at,beat_unit),eighth=divide(at,48);
 bool newbeat=!slot||beat!=divide(prev,beat_unit),neweight=!slot||eighth!=divide(prev,48);
 unsigned phase=eighth&7u,idx=remainder(slot,n);
 switch(md){
 case 42:return 1u<<idx; // swung grid, chord-tone line
 case 43:return neweight&&(phase==0||phase==3||phase==6)?all:0; // comp
 case 44:return newbeat?1u<<remainder(beat,n):0; // walking chord tones
 case 45:return newbeat?(beat==0?1u:upper):0; // bass, then chords on beats
 case 46:return (slot&7u)==3u?0:1u<<remainder(slot+(slot>>1),n); // bebop-like syncopation
 case 47:if(newbeat&&(beat&1u)==0)return 1u;return neweight&&(phase==1||phase==3||phase==4||phase==6||phase==7)?upper:0;
 case 48:return neweight&&(phase==0||phase==3||phase==6||phase==7)?(phase==0?1u:upper):0;
 case 49:return (slot&3u)==3u?0:1u<<((slot&1u)?n-1-(idx>>1):idx>>1);
 case 50:if(!slot)return upper;if(live_random){unsigned pick=random_index(5);return pick==0?0:pick==1?upper:1u<<random_index(n);}return (slot&3u)==3u?0:1u<<idx;
 default:return 0;
 }
}
static unsigned strum_spacing(unsigned delay,unsigned tick){return max_u(delay,tick);}
static unsigned strum_stride(unsigned interval,unsigned span,unsigned pause,unsigned tick){
 // One whole stroke occupies one rhythmic slot. Pause is a minimum gap.
 return max_u(interval,span+max_u(pause,tick?tick:1));
}
static void apply_rhythm(unsigned md,unsigned phase){
 // Delays alternate grid steps across riff boundaries, without changing tempo.
 if(is_strum(md)){
   if(!pitch_count)return;
   // Swing/humanize the whole stroke, not individual strings. Keep it inside its grid slot.
   for(unsigned k=0;k<stroke_count(md);++k){unsigned first=k*pitch_count,last=first+pitch_count-1;unsigned d=((k+phase)&1)?divide(interval_us*cycle_swing,100):0;
     if(k&&cycle_human)d+=random_index(1+divide(divide(interval_us,8)*cycle_human,100));
     unsigned gap=max_u(cycle_pause,tick_us?tick_us:1);
     unsigned room=(k+1)*stroke_stride-1-steps[last].offset;
     if(room>gap)room-=gap;else room=0;if(d>room)d=room;
     for(unsigned i=first;i<=last;++i)steps[i].offset+=d;
   }
   // Note expiry is independent of the riff boundary; no bar padding.
   return;
 }
 for(unsigned i=0;i<step_count;++i){unsigned grid=is_jazz(md)?divide(steps[i].offset,interval_us):i;unsigned sw=cycle_swing;if((md==42||md==46)&&!sw)sw=33;unsigned d=((grid+phase)&1)?divide(interval_us*sw,100):0;if(i&&cycle_human)d+=random_index(1+divide(divide(interval_us,8)*cycle_human,100));if(is_jazz(md)&&d>=cycle_us-steps[i].offset)d=cycle_us-steps[i].offset-1;steps[i].offset+=d;}
 if(!is_jazz(md)&&cycle_bar_us){unsigned end=step_count?steps[step_count-1].offset+gate_us:cycle_us;cycle_us=bar_round(max_u(cycle_us,end),cycle_bar_us);}
}
static void make_cycle(unsigned r,unsigned v,unsigned md,unsigned t,unsigned rt,unsigned tempo,unsigned g,unsigned vc=0,bool defer_rhythm=false){
 last_voicing=vc;cycle_swing=swing;cycle_human=humanize;cycle_strum=strum_delay;cycle_range=octave_range;last_range=cycle_range;cycle_accent=accent;cycle_velocity_setting=velocity_setting;cycle_vel=cycle_velocity_setting?cycle_velocity_setting:v;playing_mode=md;last_root=r;last_type=t;
 // 60,000,000 / BPM * rate.units / 96, calculated without compiler division helpers.
 // Reduce before multiplying, max 3,000,000*384 < 2^32.
 interval_us=tempo?divide(divide(60000000u,tempo)*rates[rt].units,96):tick_us*rates[rt].units;gate_us=divide(interval_us*g,100);if(gate_us<1000)gate_us=1000;
 cycle_meter=meter;cycle_pause=stroke_count(md)>1?multi_pause*1000u:0;stroke_stride=interval_us;
 unsigned mt=effective_meter(md,cycle_meter),quarter=tempo?divide(60000000u,tempo):tick_us*96u;
 cycle_bar_us=(cycle_meter||is_jazz(md))?divide(quarter*meters[mt].beats*meters[mt].unit,96):0;
 make_pitches(r,t,md,vc);step_count=0;index_step=0;unsigned n=pitch_count;
 if(md==44&&n){ // Walking bass uses the selected pitch classes, one octave lower where possible.
   if(pitches[0]>=12)for(unsigned i=0;i<n;++i)pitches[i]-=12;
 }
 if(!n){cycle_us=cycle_bar_us?cycle_bar_us:interval_us;return;}
 switch(md){
 case 0:push((1u<<n)-1,0);break;
 case 1:asc();break;
 case 2:desc();break;
 case 3:asc();for(unsigned i=n-1;i;--i)one(i-1);break;
 case 4:desc();for(unsigned i=1;i<n;++i)one(i);break;
 case 5:asc();desc();break;
 case 6:desc();asc();break;
 case 7:shuffle(true);break;
 case 8:shuffle(false);break;
 case 9:for(unsigned i=0;i<n;++i)one((i&1)?n-1-(i>>1):i>>1);break;
 case 10:{int l=(int)((n-1)>>1),h=l+1;one(l--);if(n&1){while(l>=0||h<(int)n){if(l>=0)one(l--);if(h<(int)n)one(h++);}}else{while(l>=0||h<(int)n){if(h<(int)n)one(h++);if(l>=0)one(l--);}}break;}
 case 11:case 12:case 23:case 31:case 32:case 33:case 34:case 35:case 36:case 37:case 38:case 39:case 40:case 41:{
   unsigned spacing=strum_spacing(cycle_strum*1000u,tick_us);
   stroke_stride=strum_stride(interval_us,(n-1)*spacing,cycle_pause,tick_us);
   const char* pattern=strum_pattern(md);for(unsigned k=0;pattern[k];++k)for(unsigned i=0;i<n;++i)push(1u<<(pattern[k]=='U'?i:n-1-i),k*stroke_stride+i*spacing);break;}
 case 13:asc();break;
 case 14:desc();break;
 case 15:for(unsigned i=1;i<n;++i){one(0);one(i);}if(n==1)one(0);break;
 case 16:asc();break;
 case 17:desc();break;
 case 18:if(n>=4){one(0);one(2);one(1);one(3);for(unsigned i=4;i<n;++i)one(i);}else asc();break;
 case 19:asc();for(unsigned i=n-1;i>1;--i)one(i-1);break;
 case 20:if(n>=4){one(0);one(3);one(1);one(2);for(unsigned i=4;i<n;++i)one(i);}else asc();break;
 case 21:if(n>=2){push(1u|(1u<<(n-1)),0);for(unsigned i=1;i+1<n;++i)one(i);}else one(0);break;
 case 22:shuffle(false);break;
 case 24:case 25:case 26:{unsigned upper=((1u<<n)-1)&~1u;if(!upper)upper=1;one(0);push(upper,step_count*interval_us);if(md==25)push(upper,step_count*interval_us);if(md==26){unsigned bass=0;for(unsigned i=1;i<n;++i)if(pc(pitches[i])==pc(r+7)){bass=i;break;}if(!bass&&n>1)bass=1;one(bass);push(upper,step_count*interval_us);}break;}
 case 27:for(unsigned i=0;i<n;++i){one(i);one(i);}break;
 case 28:asc();break;
 case 29:desc();break;
 case 30:asc();break;
 default:if(is_jazz(md)){unsigned units=rates[rt].units,bar_units=meters[mt].beats*meters[mt].unit;
   for(unsigned k=0;k*units<bar_units&&k<step_max;++k){unsigned at=k*interval_us;if(at>=cycle_bar_us)break;unsigned mask=jazz_mask(md,k,units,n,mt,true);if(mask)push(mask,at);}
   if(!step_count)push((1u<<n)-1,0);
 }break;
 }
 cycle_us=is_jazz(md)?cycle_bar_us:is_strum(md)?stroke_count(md)*stroke_stride:step_count*interval_us;
 if(!defer_rhythm)apply_rhythm(md,0);

 
}
static void fire(unsigned i,unsigned now){
 unsigned mask=steps[i].mask;unsigned deadline=is_strum(playing_mode)?now+gate_us:epoch+steps[i].offset+gate_us;
 if(is_jazz(playing_mode)&&due(deadline,epoch+cycle_us))deadline=epoch+cycle_us;
 if(playing_mode==13||playing_mode==14)deadline=epoch+steps[step_count-1].offset+gate_us;
 if(due(now,deadline))deadline=now+1000;
 int vel=(int)cycle_vel;if(i==0)vel+=(int)divide(cycle_accent*27,100);if(cycle_human){unsigned jitter=divide(cycle_human*10,100);vel+=(int)random_index(2*jitter+1)-(int)jitter;}vel=clamp(vel,1,127);
 for(unsigned j=0;j<pitch_count;++j)if(mask&(1u<<j)){unsigned n=pitches[j];end_note(n);if(op1f_note_on(&op1f_card_chordiator,n,(unsigned)vel,0)){sounding[n]=1;off_at[n]=deadline;}}
}
extern "C" void chordiator_tick(const Op1fTick* t) OP1F_NAMED("chordiator_tick");
// OFF ignores timed play modes and plays a sustained block chord, with no expiry.
static void sustain_chord(){
 current_serial=snapshot_serial;
 if(!snapshot_pressed){if(active)all_off();active=0;return;}
 unsigned ct=type,vc=voicing;
 if(active&&last_arp==arp_mode&&last_voicing==vc&&(arp_mode?same_notes():(last_root==snapshot_root&&last_type==ct)))return;
 all_off();save_source();last_root=last_arp?arp_root(last_notes,last_count):snapshot_root;last_type=ct;last_voicing=vc;cycle_range=1;make_pitches(snapshot_root,last_type,0,vc);
 for(unsigned i=0;i<pitch_count;++i){unsigned n=pitches[i];if(op1f_note_on(&op1f_card_chordiator,n,velocity_setting?(unsigned)velocity_setting:snapshot_vel,0))sounding[n]=1;}
 active=1;
}
static bool begin_timed(unsigned at,unsigned rt,bool once,bool continuing=false){
 // A held key wins; otherwise the most recent unconsumed short tap plays once.
 bool tap=snapshot_serial!=current_serial;current_serial=snapshot_serial;
 if(!tap&&(once||!snapshot_pressed)){active=0;return false;}
 unsigned next_root=!once&&snapshot_pressed?snapshot_root:snapshot_tap_root;
 unsigned md=mode,ct=type,vc=voicing;if(!arp_mode&&md==30)md=0;
 if(arp_mode)next_root=arp_root(snapshot_notes,snapshot_count);
 bool skip_first=!once&&continuing&&last_arp==arp_mode&&(!arp_mode||same_notes())&&(md==3||md==4)&&md==playing_mode&&next_root==last_root&&ct==last_type&&vc==last_voicing&&(unsigned)octave_range==last_range;
 save_source();epoch=at;make_cycle(next_root,!once&&snapshot_pressed?snapshot_vel:snapshot_tap_vel,md,ct,rt,bpm,gate,vc,true);
 // The previous cycle already played this turnaround note. Skip it only
 // for a continuous repeat of the same voicing/mode, not for new roots.
 if(skip_first&&step_count>1){for(unsigned i=1;i<step_count;++i){steps[i-1]=steps[i];steps[i-1].offset-=interval_us;}--step_count;cycle_us-=interval_us;}
 if(!continuing||is_jazz(md)||(cycle_meter&&!is_strum(md)))swing_phase=0;
 apply_rhythm(md,swing_phase);
 swing_phase^=(is_jazz(md)?0u:is_strum(md)?stroke_count(md):step_count)&1u;
 active=1;return true;
}
extern "C" void chordiator_tick(const Op1fTick* t){
 if(t->bytes<32||t->host!=0)return;
 // The SDK supplies elapsed nominal microseconds per sequencer pulse (96 PPQN).
 // AUTO uses the nominal host tick period; manual tempo retains its own interval.
 tick_us=t->us;if(!tick_us)return;if(t->tempo)host_tempo=t->tempo;tick_time+=tick_us;unsigned now=tick_time;int rt=rate;bool once=playback_once!=0;snapshot(once&&rt!=off_rate);
 if(sustaining){
   if(rt==off_rate){sustain_chord();return;}
   all_off();active=0;sustaining=0;
 }
 expire(now);
 if(active){
   // Do not change root or other cycle settings while a timed riff is in flight.
   while(index_step<step_count&&due(now,epoch+steps[index_step].offset)){fire(index_step,now);++index_step;}
   if(!due(now,epoch+cycle_us))return;
   if(!is_strum(playing_mode))all_off();
   active=0;
   unsigned next=epoch+cycle_us;if(due(now,next+cycle_us))next=now;
   if(rt==off_rate){sustaining=1;sustain_chord();return;}
   if(!begin_timed(next,(unsigned)rt,once,true))return;
 }else{
   if(rt==off_rate){sustaining=1;sustain_chord();return;}
   if(!begin_timed(now,(unsigned)rt,once))return;
 }
 while(index_step<step_count&&due(now,epoch+steps[index_step].offset)){fire(index_step,now);++index_step;}
}
extern "C" void chordiator_run(unsigned host,unsigned how) OP1F_NAMED("chordiator_run");
extern "C" void chordiator_run(unsigned host,unsigned how){if(host!=0)return;running=how==OP1F_RUN_ON;if(!running){all_off();active=0;sustaining=0;tick_time=0;unsigned m=op1f_mask();for(unsigned i=0;i<152;++i){held[i]=0;held_vel[i]=0;}held_count=0;tap_count=0;last_count=0;last_arp=0;latch_valid=0;current_serial=serial;ui_clear_serial=serial;op1f_unmask(m);}}
extern "C" int chordiator_playing(unsigned host) OP1F_NAMED("chordiator_playing");
extern "C" int chordiator_playing(unsigned host){return host==0&&active;}
extern "C" void chordiator_shown(unsigned where,unsigned how) OP1F_NAMED("chordiator_shown");
extern "C" void chordiator_shown(unsigned where,unsigned how){visible=where==0&&(how&OP1F_SHOWN_UP);if(!visible){menu_open=0;menu_edit=0;}}
extern "C" int chordiator_input(const Op1fInput* e) OP1F_NAMED("chordiator_input");
enum Setting { SET_TEMPO, SET_GATE, SET_SWING, SET_HUMANIZE, SET_STRUM, SET_OCTAVE, SET_ACCENT, SET_VELOCITY, SET_PAUSE, SET_METER, SET_PLAYBACK, SET_EXIT };
static const char* const settings_names[]={"TEMPO","GATE","SWING","HUMANIZE","STRUM DELAY","OCTAVE RANGE","ACCENT","VELOCITY","MULTI STRUM PAUSE","TIME SIGNATURE","PLAYBACK","EXIT"};
static const unsigned menu_rows=5;
static void adjust_setting(unsigned i,int d){switch(i){case SET_TEMPO:if(d>0)bpm=bpm?clamp(bpm+1,20,300):20;else if(d<0)bpm=bpm>20?bpm-1:0;break;case SET_GATE:gate=clamp(gate+d,1,100);break;case SET_SWING:swing=clamp(swing+d,0,50);break;case SET_HUMANIZE:humanize=clamp(humanize+d,0,100);break;case SET_STRUM:strum_delay=clamp(strum_delay+d,1,50);break;case SET_OCTAVE:octave_range=clamp(octave_range+d,1,4);break;case SET_ACCENT:accent=clamp(accent+d,0,100);break;case SET_VELOCITY:velocity_setting=clamp(velocity_setting+d,0,127);break;case SET_PAUSE:multi_pause=clamp(multi_pause+d*5,0,200);break;case SET_METER:meter=clamp(meter+d,0,meter_count-1);break;case SET_PLAYBACK:if(d)playback_once=d<0;break;}}
static void scroll_settings(int d){menu_index=clamp((int)menu_index+d,0,SET_EXIT);if(menu_index<menu_top)menu_top=menu_index;else if(menu_index>=menu_top+menu_rows)menu_top=menu_index-menu_rows+1;}
extern "C" int chordiator_input(const Op1fInput* e){
 if(e->bytes<40||!visible||!e->mine||e->thread!=OP1F_KEY_THREAD)return 0;
 // SDK: click 57 = red encoder, generated on release only if not turned.
 if(e->key==57&&(e->what==OP1F_DOWN||e->what==OP1F_DOWN_SHIFT)){if(e->shift)return 0;if(!menu_open){menu_open=1;menu_index=0;menu_edit=0;menu_top=0;}else if(menu_edit){menu_edit=0;}else if(menu_index==SET_EXIT){menu_open=0;}else menu_edit=1;return 1;}
 if(e->what!=OP1F_TURN||e->key>3)return 0;
 int d=e->turn>0?1:e->turn<0?-1:0;
 if(menu_open){if(e->key==3){if(menu_edit)adjust_setting(menu_index,d);else scroll_settings(d);}return 1;}
 if(e->key==0){unsigned before_arp=arp_mode;int before_type=type;if(e->shift){if(d){arp_mode=d>0;if(!arp_mode&&mode==30)mode=29;}}else if(!arp_mode)type=clamp(type+d,0,chord_count-1);if(before_arp!=arp_mode||before_type!=type){unsigned m=op1f_mask();ui_clear_serial=serial;op1f_unmask(m);}}if(e->key==1){if(e->shift)adjust_setting(SET_PAUSE,d);else if(d){int next=clamp(mode+d,0,mode_count-1);if(!arp_mode&&next==30)next+=d;mode=next;}}if(e->key==2){if(e->shift)adjust_setting(SET_METER,d);else rate=clamp(rate+d,off_rate,18);}if(e->key==3){if(e->shift){if(d)set_hold(d>0);}else voicing=clamp(voicing+d,0,17);}return 1;
}
static const unsigned white=OP1F_COLOUR(230,230,230),grey=OP1F_COLOUR(120,130,140),blue=OP1F_COLOUR(65,180,255),green=OP1F_COLOUR(70,220,110),yellow=OP1F_COLOUR(255,215,30),red=OP1F_COLOUR(240,75,60);
static void text(void* c,int x,int y,const char* s,unsigned color,int scale=2){op1f_paint_text(c,x,y,s,color,scale);}
static void setting_value(char* s,unsigned i){char* p=s;switch(i){case SET_TEMPO:if(!bpm)add(p,"AUTO");else {p=num(p,bpm);add(p," BPM");}break;case SET_GATE:p=num(p,gate);add(p,"%");break;case SET_SWING:p=num(p,swing);add(p,"%");break;case SET_HUMANIZE:p=num(p,humanize);add(p,"%");break;case SET_STRUM:p=num(p,strum_delay);add(p," ms");break;case SET_OCTAVE:p=num(p,octave_range);add(p," OCT");break;case SET_ACCENT:p=num(p,accent);add(p,"%");break;case SET_VELOCITY:if(!velocity_setting)add(p,"INPUT");else num(p,velocity_setting);break;case SET_PAUSE:p=num(p,multi_pause);add(p," ms");break;case SET_METER:add(p,meters[meter].name);break;case SET_PLAYBACK:add(p,playback_once?"ONCE":"REPEAT");break;default:*s=0;}}
static void draw_settings(void* c){
 char s[32];op1f_paint_box(c,0,0,480,240,OP1F_COLOUR(18,20,23));
 if(menu_edit){text(c,12,10,"BACK",red,2);text(c,12,58,settings_names[menu_index],white,3);setting_value(s,menu_index);text(c,12,110,s,red,4);if(menu_index==SET_TEMPO&&!bpm){char h[32];char* q=add(h,"OP-1: ");q=num(q,divide(host_tempo+50u,100u));add(q," BPM");text(c,12,162,h,grey,2);}text(c,12,188,"RED TURN: CHANGE / PRESS: BACK",grey,2);return;}
 for(unsigned row=0;row<menu_rows;++row){unsigned i=menu_top+row;int y=18+row*36;bool selected=i==menu_index;if(selected)op1f_paint_box(c,5,y-8,449,32,OP1F_COLOUR(55,40,38));text(c,12,y,settings_names[i],selected?red:white,2);if(i!=SET_EXIT){setting_value(s,i);unsigned n=0;while(s[n])++n;int x=445-(int)(n*12u-2u);text(c,x,y,s,selected?red:grey,2);}}
 // Five visible rows; scroll thumb reflects the number of settings.
 op1f_paint_box(c,464,10,6,184,OP1F_COLOUR(50,53,57));
 unsigned thumb=divide(184u*menu_rows,SET_EXIT+1);op1f_paint_box(c,464,10+divide((184u-thumb)*menu_top,SET_EXIT+1-menu_rows),6,thumb,grey);
}
// SDK font: 5 pixels plus 1 pixel spacing. All UI strings remain normal-size.
static unsigned row_chars(const char* s){unsigned n=0;while(*s++){++n;}return n;}
static unsigned text_width(const char* s,unsigned scale){unsigned n=row_chars(s);return n?(6u*n-1u)*scale:0;}
static unsigned row_width(unsigned n){return n?n*12u-2u:0u;}
struct GuiFrame {
 unsigned n, notes[pitch_max], count, masks[step_max], offsets[step_max];
 unsigned total, length, elapsed, md, vc, rt, r, t, mt, bar, pause, delay, tempo, tick, gt;
 bool arp, has_note, playing, repeat, hold, off;
};
// Copy playback state atomically. No UI call changes the sequencer or its RNG.
static void gui_snapshot(GuiFrame& g){
 unsigned char raw[pitch_max];unsigned raw_count=0,range=1;bool preview=false;
 unsigned m=op1f_mask();
 g.arp=arp_mode!=0;g.t=type;g.rt=(unsigned)rate;g.off=rate==off_rate;
 g.has_note=serial!=ui_clear_serial;g.playing=active!=0;g.hold=hold_enabled!=0;
 g.repeat=g.playing&&!playback_once&&!sustaining&&(held_count||(hold_enabled&&latch_valid));
 g.md=g.playing&&!sustaining?playing_mode:(unsigned)mode;
 g.vc=g.playing?last_voicing:(unsigned)voicing;
 g.r=last_root;g.n=0;g.count=0;g.total=cycle_us;g.length=gate_us;g.elapsed=tick_time-epoch;g.mt=meter;g.bar=cycle_meter?cycle_bar_us:0;g.gt=gate;g.pause=multi_pause;g.delay=strum_delay;g.tempo=bpm?bpm:divide(host_tempo+50u,100u);g.tick=tick_us;
 bool actual=g.has_note&&(g.playing||serial==current_serial)&&last_arp==(unsigned)g.arp&&(g.arp||last_type==g.t)&&(g.playing||last_voicing==g.vc);
 if(actual){g.n=pitch_count;for(unsigned i=0;i<g.n;++i)g.notes[i]=pitches[i];}
 else if(g.has_note){g.r=root;raw_count=capture_held(raw);if(!raw_count){raw_count=tap_count;for(unsigned i=0;i<raw_count;++i)raw[i]=tap_notes[i];}range=octave_range;preview=true;}
 if(actual&&g.playing&&!sustaining&&!g.off){g.count=step_count;for(unsigned i=0;i<g.count;++i){g.masks[i]=steps[i].mask;g.offsets[i]=steps[i].offset;}}
 op1f_unmask(m);
 if(preview){g.n=g.arp?build_arp(raw,raw_count,g.off?0:g.md,g.vc,g.notes,range):build_pitches(g.r,g.t,g.off?0:g.md,g.vc,g.notes,range);if(!g.off&&g.md==44&&g.n&&g.notes[0]>=12)for(unsigned i=0;i<g.n;++i)g.notes[i]-=12;}
}
static void gui_notes(void* c,const GuiFrame& g,int x,int right){
 if(x>=right)return;
 char line[48],token[8];char* out=line;*out=0;unsigned used=0;
 for(unsigned i=0;i<g.n;++i){note_name(token,g.notes[i]);unsigned next=used+(used?1u:0u)+row_chars(token);if(row_width(next)> (unsigned)(right-x)){if(row_width(used+(used?4u:3u))<=(unsigned)(right-x))add(out,used?" ...":"...");break;}if(used)out=add(out," ");out=add(out,token);used=next;}
 if(used||*line)text(c,x,27,line,white,2);
}
// Keep the main page inside the conservative 480x204 safe region inferred from the device photo.
static const int gui_bottom_y=188,gui_notes_right=366;
static void gui_hold(void* c,bool enabled){
 unsigned colour=enabled?red:OP1F_COLOUR(83,35,32);
 // SHIFT-style arrow and HOLD label share the same red state colour.
 const int cx=402, y0=25;
 for(int i=0;i<7;++i){int x=cx-i,y=y0+i;op1f_paint_box(c,x,y,2,2,colour);op1f_paint_box(c,cx+i,y,2,2,colour);if(enabled)op1f_paint_box(c,x,y,2*i+2,1,colour);}
 op1f_paint_box(c,cx-7,y0+7,5,2,colour);op1f_paint_box(c,cx+3,y0+7,5,2,colour);
 op1f_paint_box(c,cx-3,y0+9,2,7,colour);op1f_paint_box(c,cx+3,y0+9,2,7,colour);op1f_paint_box(c,cx-3,y0+15,8,2,colour);if(enabled)op1f_paint_box(c,cx-1,y0+8,4,8,colour);
 text(c,422,26,"HOLD",colour,2);
}
static void gui_play(void* c){for(int i=0;i<8;++i)op1f_paint_box(c,376+i,26+i,1,15-2*i,green);}
// Static four-lane schematic for idle preview; live mode uses actual masks and times.
static void gui_preview(GuiFrame& g){
 if(!g.n&&g.has_note)return;
 if(!g.n){g.n=4;for(unsigned i=0;i<4;++i)g.notes[i]=60+i*3;}
 unsigned n=g.n,md=g.off?0:g.md,all=(1u<<n)-1;
 g.count=0;g.total=1000;g.length=700;
 unsigned idx[step_max],count=0;
 if(is_strum(md)||is_jazz(md)){
 unsigned q=divide(60000000u,g.tempo?g.tempo:120),units=rates[g.rt<19?g.rt:10].units,interval=divide(q*units,96);if(!interval)interval=1;
 unsigned mt=effective_meter(md,g.mt);g.bar=(g.mt||is_jazz(md))?divide(q*meters[mt].beats*meters[mt].unit,96):0;
 g.length=max_u(1000u,divide(interval*g.gt,100));
 if(is_strum(md)){unsigned spacing=strum_spacing(g.delay*1000u,g.tick),stride=strum_stride(interval,(n-1)*spacing,stroke_count(md)>1?g.pause*1000u:0,g.tick);const char* pattern=strum_pattern(md);for(unsigned k=0;pattern[k];++k)for(unsigned i=0;i<n;++i){g.masks[g.count]=1u<<(pattern[k]=='U'?i:n-1-i);g.offsets[g.count++]=k*stride+i*spacing;}g.total=stroke_count(md)*stride;}
 else {unsigned bu=meters[mt].beats*meters[mt].unit;g.total=g.bar;for(unsigned k=0;k*units<bu&&k<step_max;++k){unsigned at=k*interval;if(at>=g.total)break;unsigned mask=jazz_mask(md,k,units,n,mt,false);if(mask){g.masks[g.count]=mask;g.offsets[g.count++]=at;}}}
 return; }
 if(md==0){g.count=1;g.masks[0]=all;g.offsets[0]=0;return;}
 if(md==24||md==25||md==26){unsigned upper=all&~1u;if(!upper)upper=1;g.count=md==24?2:md==25?3:4;for(unsigned i=0;i<g.count;++i){g.masks[i]=(i==0)?1u:(md==26&&i==2)?(n>1?2u:1u):upper;g.offsets[i]=i*1000;}g.total=g.count*1000;return;}
 bool down=md==2||md==4||md==6||md==12||md==14||md==17||md==29;
 if(md==9){for(unsigned i=0;i<n;++i)idx[count++]=(i&1)?n-1-(i>>1):i>>1;}
 else if(md==10){int l=(int)((n-1)>>1),h=l+1;idx[count++]=l--;while(l>=0||h<(int)n){if(n&1){if(l>=0)idx[count++]=l--;if(h<(int)n)idx[count++]=h++;}else{if(h<(int)n)idx[count++]=h++;if(l>=0)idx[count++]=l--;}}}
 else if(md==15){for(unsigned i=1;i<n;++i){idx[count++]=0;idx[count++]=i;}if(n==1)idx[count++]=0;}
 else if(md==18||md==20){if(n>=4){idx[count++]=0;idx[count++]=md==18?2:3;idx[count++]=1;idx[count++]=md==18?3:2;for(unsigned i=4;i<n;++i)idx[count++]=i;}else for(unsigned i=0;i<n;++i)idx[count++]=i;}
 else if(md==7||md==8||md==22){for(unsigned i=0;i<n;++i)idx[count++]=(i&1)?(i>>1):n-1-(i>>1);}
 else if(md==21&&n>=2){g.count=n-1;g.masks[0]=1u|(1u<<(n-1));g.offsets[0]=0;for(unsigned i=1;i+1<n;++i){g.masks[i]=1u<<i;g.offsets[i]=i*1000;}g.total=g.count*1000;return;}
 else {for(unsigned i=0;i<n;++i){idx[count++]=down?n-1-i:i;if(md==27)idx[count++]=i;}if(md==3||md==4||md==5||md==6||md==19){unsigned begin=(md==5||md==6)?0:1;unsigned end=md==19?n-1:n;for(unsigned i=begin;i<end;++i)idx[count++]=down?i:n-1-i;}}
 g.count=count;g.total=count*1000;
 for(unsigned i=0;i<count;++i){g.masks[i]=1u<<idx[i];g.offsets[i]=i*1000;}
}
static unsigned gui_x(unsigned time,unsigned total){if(time>=total)return 440;unsigned unit=divide(total,1000);if(!unit)unit=1;unsigned pos=divide(time,unit);unsigned max=divide(total,unit);if(!max)return 0;unsigned x=divide(pos*440,max);return x>440?440:x;}
static const unsigned roll_green=OP1F_COLOUR(42,148,80),roll_active=OP1F_COLOUR(84,224,119),roll_ink=OP1F_COLOUR(8,18,12);
static void gui_pattern(void* c,GuiFrame& g){
 bool live=g.count&&g.playing;
 if(!g.count)gui_preview(g);
 if(!g.n||!g.count||!g.total)return;
 const int left=20,top=58,h=112;
 // One shared layout for CHORD, ARP, STRUM, picking and every other mode.
 // At least five guides; center the occupied lanes even for an even note count.
 unsigned lanes=g.n<5?5:g.n;
 unsigned lane=divide(h,lanes);if(lane<3)lane=3;unsigned bar=lane>8?lane-5:lane-1;
 int note_top=top+(int)divide(h-g.n*lane,2);
 unsigned empty_above=(lanes-g.n)>>1;
 int grid_top=note_top-(int)(empty_above*lane);
 unsigned grid=OP1F_COLOUR(40,44,48),unused=OP1F_COLOUR(24,28,32);
 for(unsigned i=0;i<lanes;++i){int y=grid_top+(int)(i*lane+(lane>>1));op1f_paint_box(c,left,y,440,1,(i>=empty_above&&i<empty_above+g.n)?grid:unused);}
 unsigned ranks[pitch_max];for(unsigned i=0;i<g.n;++i){unsigned rank=0;for(unsigned j=0;j<g.n;++j)if(g.notes[j]<g.notes[i])++rank;ranks[i]=rank;}
 // Precompute note labels once per frame, never label the synthetic idle preview.
 char labels[pitch_max][8];unsigned label_width[pitch_max];
 if(g.has_note&&bar>=7)for(unsigned j=0;j<g.n;++j){note_name(labels[j],g.notes[j]);label_width[j]=text_width(labels[j],1);}
 if(live&&g.bar){for(unsigned at=g.bar,k=0;at<g.total&&k<32;at+=g.bar,++k)op1f_paint_box(c,left+gui_x(at,g.total),top,1,h,OP1F_COLOUR(64,68,72));}
 unsigned cursor=live?gui_x(g.elapsed,g.total):0;
 for(unsigned i=0;i<g.count;++i){unsigned start=g.offsets[i],end=start+g.length;
 // At a repeat of the same pitch, MIDI must release the old voice before retriggering.
 if(is_strum(g.md)&&!g.off){unsigned k=divide(i,g.n),pos=i-k*g.n,next=(k+1)*g.n;const char* pattern=strum_pattern(g.md);if(next<g.count){next+=pattern[k]==pattern[k+1]?pos:g.n-1-pos;if(next<g.count&&end>g.offsets[next])end=g.offsets[next];}}
 if(g.md==13||g.md==14)end=g.offsets[g.count-1]+g.length;
 unsigned x=gui_x(start,g.total),right=gui_x(end,g.total);if(x>=440)continue;if(right<=x)right=x+1;
 unsigned colour=live&&g.elapsed>=start&&g.elapsed<end?roll_active:roll_green;
 for(unsigned j=0;j<g.n;++j)if(g.masks[i]&(1u<<j)){int y=note_top+(int)((g.n-1-ranks[j])*lane+((lane-bar)>>1));unsigned w=right-x;op1f_paint_box(c,left+x,y,w,bar,colour);
 // Prefer normal-size text; smaller glyphs only when needed. Never overflow a bar.
 if(g.has_note&&bar>=7&&w>=label_width[j]+4){unsigned scale=(bar>=14&&w>=label_width[j]*2+4)?2:1;
 unsigned tw=label_width[j]*scale;int tx=left+x+(int)((w-tw)>>1),ty=y+(int)((bar-7*scale)>>1);
 text(c,tx,ty,labels[j],roll_ink,scale);}}}
 if(live)op1f_paint_box(c,left+(cursor==440?439:cursor),top-4,2,h+8,white);
}
static unsigned mode_width(unsigned md){return is_strum(md)?text_width("STRUM",2)+8+stroke_count(md)*12u:text_width(modes[md],2);}
static void draw_mode(void* c,unsigned md){
 if(!is_strum(md)){text(c,12,gui_bottom_y,modes[md],yellow,2);return;}
 text(c,12,gui_bottom_y,"STRUM",yellow,2);
 const char* p=strum_pattern(md);int x=12+(int)text_width("STRUM",2)+8;
 for(unsigned k=0;p[k];++k,x+=12){int y=gui_bottom_y;bool up=p[k]=='U';op1f_paint_box(c,x+4,y+2,2,10,yellow);for(int i=0;i<5;++i){int yy=up?y+i:y+13-i;op1f_paint_box(c,x+4-i,yy,2+2*i,1,yellow);}}
}
extern "C" void chordiator_frame(const Op1fFrame* f) OP1F_NAMED("chordiator_frame");
extern "C" void chordiator_frame(const Op1fFrame* f){
 if(f->bytes<40)return;
 if(!stood&&op1f_page_stand_in(&op1f_card_chordiator,0,0))stood=1;
 if(!visible||f->page!=&op1f_card_chordiator||!f->canvas)return;
 void* c=f->canvas;if(menu_open){draw_settings(c);return;}
 GuiFrame g;gui_snapshot(g);op1f_paint_box(c,0,0,480,240,OP1F_COLOUR(10,12,15));
 char title[32];char* p=title;*p=0;if(g.arp)add(p,"ARP");else {if(g.has_note)p=add(p,names[pc(g.r)]);add(p,g.t==1?"min":chords[g.t].name);}
 text(c,12,26,title,blue,2);if(g.has_note)gui_notes(c,g,12+(int)text_width(title,2)+14,gui_notes_right);
 if(g.playing)gui_play(c);
 gui_hold(c,g.hold);
 gui_pattern(c,g);
 op1f_paint_box(c,12,180,456,1,OP1F_COLOUR(50,54,59));
 const char* vc=voicing_names[g.vc],*rv=f->shift?meters[g.mt].name:g.off?"OFF":rates[g.rt].name;
 unsigned rx=468-text_width(rv,2),vx=12+mode_width(g.md)+18;
 // Even the longest labels fit at normal scale; keep a gap before white value.
 if(vx+text_width(vc,2)+12>rx)vx=rx-text_width(vc,2)-12;
 draw_mode(c,g.md);text(c,vx,gui_bottom_y,vc,red,2);text(c,rx,gui_bottom_y,rv,white,2);
}
