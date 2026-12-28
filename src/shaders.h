#pragma once
static const char* GL_HEAD = "#version 300 es\nprecision highp float;precision highp int;precision highp sampler2DShadow;precision mediump sampler3D;precision mediump sampler2DArray;\n";
// Shared by everything lit: sky colour, fog, two shadow maps, a simple surrounding for reflections.
static const char* GL_LIT = R"(
uniform vec3 uEye,uSun,uSunCol,uZen,uHor,uAmb;uniform float uFog,uLights,uExp,uClock,uKeen;
uniform mat4 uFar,uNear;uniform sampler2DShadow uFarT,uNearT;uniform highp sampler2D uNearD;uniform vec2 uPen;uniform sampler2D uNoise;uniform sampler2DArray uSurf,uNrm;uniform sampler3D uGrain;
vec3 skyc(vec3 d){float h=max(d.y,0.);vec3 c=mix(uHor,uZen,1.-exp(-h*3.4));float s=max(dot(d,uSun),0.);
 return c+uSunCol*(pow(s,5.)*.07+pow(s,48.)*.16);}
vec3 around(vec3 r,float soft){vec3 g=uHor*.16+uAmb*.10;vec3 c=mix(g,mix(uHor,uZen,1.-exp(-max(r.y,0.)*2.6)),smoothstep(-soft,soft+.04,r.y));return c;}
// What a shiny thing mirrors in the city: sky, a skyline with rows of windows, the street. The rougher, the more it melts together.
float h1(float n){return fract(sin(n*12.9898)*43758.547);}
vec3 mirror(vec3 r,vec3 p,float rough){
#ifdef NOMIRROR
 return around(r,.25);
#endif
 float a=atan(r.x,r.z)*3.2+floor(p.x*.024)+floor(p.z*.024)*.7,id=floor(a),f=fract(a),h=.12+.50*h1(id),h2=.12+.50*h1(id+1.);h=mix(h,h2,smoothstep(1.-rough*.8-.02,1.,f));float e=.012+rough*.42;
 vec3 sky=mix(uHor,uZen,1.-exp(-max(r.y,0.)*2.6))+uSunCol*(pow(max(dot(r,uSun),0.),mix(60.,6.,rough))*mix(.55,.14,rough)),wall=mix(uHor*.20+uAmb*.16,uHor*.34+uAmb*.10,h1(id+7.));
 float win=step(.35,fract(a*6.))*step(.42,fract(r.y*22.));wall*=mix(1.+.75*(win-.4),1.,smoothstep(.02,.25,rough));wall+=vec3(1.,.70,.36)*win*step(.55,h1(floor(a*6.)+floor(r.y*22.)*31.))*uLights*.35*(1.-rough);
 vec3 c=mix(wall,sky,smoothstep(h-e,h+e,r.y));return mix(uHor*.11+uAmb*.09,c,smoothstep(-.03-e,.02+e*.5,r.y));}
float shade(vec3 p,vec3 n){
#ifdef DISTANT
 vec3 r=(uFar*vec4(p+n*.7,1.)).xyz*.5+.5;return texture(uFarT,vec3(r.xy,r.z-.0006));
#else
 vec3 q=(uNear*vec4(p+n*.045,1.)).xyz*.5+.5;vec2 e=abs(q.xy-.5);float m=max(e.x,e.y),f=1.;
 if(m>.42){vec3 r=(uFar*vec4(p+n*.7,1.)).xyz*.5+.5;f=texture(uFarT,vec3(r.xy,r.z-.0006));}
 if(m<.5){float k=1.;
vec2 o=vec2(.055,.032)/uPen.y;
#if defined(WALL)||defined(NOPEN)
 k=(texture(uNearT,vec3(q.xy+o,q.z-.0009))+texture(uNearT,vec3(q.xy-o,q.z-.0009)))*.5;
#else
 if(m<.36){ // how far away is whatever blocks the sun? The further, the softer the edge.
  float s=0.,c=0.;vec2 g=vec2(.21,.13)/uPen.y;for(int i=0;i<4;i++){float z=texture(uNearD,q.xy+(i<2?g:vec2(-g.y,g.x))*(float(i&1)*2.-1.)).r;if(z<q.z-.0012){s+=z;c+=1.;}}
  if(c<.5)k=1.;else if(c>3.5&&texture(uNearT,vec3(q.xy,q.z-.0016))<.01)k=0.;else{
  float w=clamp((q.z-s/c)*uPen.x*.034,.030,.34)/uPen.y,b=.0009+w*uPen.y*.0011;k=texture(uNearT,vec3(q.xy,q.z-b))*.16;
#ifdef TAPS4
  vec2 e1=vec2(.83,.55)*w,e2=vec2(-.34,.52)*w;k=k*1.25+.2*(texture(uNearT,vec3(q.xy+e1,q.z-b))+texture(uNearT,vec3(q.xy-e1,q.z-b))+texture(uNearT,vec3(q.xy+e2,q.z-b))+texture(uNearT,vec3(q.xy-e2,q.z-b)));}}
#else
  for(int i=0;i<7;i++){float a=float(i)*.8976+.4;k+=texture(uNearT,vec3(q.xy+vec2(cos(a),sin(a))*w*(i%2==0?1.:.55),q.z-b))*.12;}}}
#endif
 else k=(texture(uNearT,vec3(q.xy+o,q.z-.0009))+texture(uNearT,vec3(q.xy-o,q.z-.0009)))*.5;
#endif
 f=mix(k,f,smoothstep(.42,.5,m));}
 return f;
#endif
}
vec3 fogit(vec3 c,vec3 p){vec3 v=p-uEye;float d=length(v);v/=d;float f=1.-exp(-d*uFog*exp(-max(p.y,0.)*.004)),s=max(dot(v,uSun),0.);return mix(c,uHor*.92+uSunCol*(.12*s*s*s),f);}
vec4 tone(vec3 c){c*=uExp;c=c*(2.51*c+.03)/(c*(2.43*c+.59)+.14);return vec4(sqrt(clamp(c,0.,1.)),0.);}
// Layered noise. Scales and angles that never line up, so the sum has no visible repeat. All are centred on 0.
const mat2 T1=mat2(.8,.6,-.6,.8),T2=mat2(.3846,.9231,-.9231,.3846);
vec2 patches(vec2 p){vec2 a=texture(uNoise,T1*p*.0213).rg,b=texture(uNoise,T2*p*.00871+.37).rg;return vec2(a.r*.55+b.g*.45,a.g*.5+b.r*.5)-.5;}
float fine(vec2 p){
#ifdef NOFINE
 return 0.;
#endif
 float g=texture(uNoise,T2*p*.271).r*.5-.25,k=smoothstep(.022,.030,gl_FragCoord.w);if(k>0.)g+=(texture(uNoise,T1*p*1.37).g*.5-.25)*k;return g;} // the finer half is smaller than a pixel from 45 m on (w is 1 / distance)
vec3 mottle(vec3 c,vec2 big,float g,float k){return c*max(1.+k*(big.x*.62+g*.46),.2)*(1.+k*big.y*vec3(.16,.01,-.17));}
vec3 mottle3(vec3 c,vec3 p,float k){
#ifdef NOGRAIN
 return c;
#endif
 vec3 q=vec3(dot(p,vec3(.80,.36,.48)),dot(p,vec3(-.60,.48,.64)),dot(p,vec3(0.,-.80,.60)));
 vec4 a=texture(uGrain,q*.187);float g=texture(uGrain,q.yzx*2.9).b-.5;return mottle(c,vec2(a.b,a.a*.5+.25)-.5,g,k);}
// A tiling texture without the repeat: two copies, each moved by whole bricks or slabs so the joints still meet, fading into each other.
vec4 twin(vec2 u,float k,float n,out float w){n*=9.;float e=floor(n*.5+.5)*2.,o=floor(n*.5)*2.+1.;w=smoothstep(.30,.70,abs(n-e));
 return vec4(u+floor(fract(e*vec2(.3819,.6180)+.1)*k)/k,u+floor(fract(o*vec2(.7548,.5698)+.3)*k)/k);}
vec4 surf(vec2 u,float l,float n){
#ifdef NOTWIN
 return texture(uSurf,vec3(u,l));
#endif
 float w;vec4 q=twin(u,l==3.?4.:8.,n,w);
#ifdef PICK
 if(w<.004)return texture(uSurf,vec3(q.xy,l));if(w>.996)return texture(uSurf,vec3(q.zw,l));
#endif
 return mix(texture(uSurf,vec3(q.xy,l)),texture(uSurf,vec3(q.zw,l)),w);}
// Normal map: 0 stone, 1 asphalt. xy is the slope along the surface, z how open it is (0 deep in a crack).
// Worn patches show their cracks in full, the rest only faintly.
vec3 relief(vec2 u,float l,vec2 big){
#ifdef NOBUMP
 return vec3(0.,0.,.93);
#endif
 float near=smoothstep(.024,.034,gl_FragCoord.w);if(near<=0.)return vec3(0.,0.,.93); // cracks are too thin to see beyond 42 m
 float n=big.y+.5,k=smoothstep(.02,.17,big.x*.6-big.y*.8),w;vec4 q=twin(u,8.,n,w);vec3 t;
#ifdef PICK
 if(w<.004)t=texture(uNrm,vec3(q.xy,l)).rgb;else if(w>.996)t=texture(uNrm,vec3(q.zw,l)).rgb;else
#endif
 t=mix(texture(uNrm,vec3(q.xy,l)).rgb,texture(uNrm,vec3(q.zw,l)).rgb,w);return vec3((t.xy*2.-1.)*mix(.38,1.,k)*near,mix(.93,mix(1.,t.z,.18+.82*k),near));}
float h21(vec2 p){p=fract(p*vec2(.1031,.1130));p+=dot(p,p.yx+33.33);return fract((p.x+p.y)*p.x);}
)";
static const char* CITY_V = R"(
layout(location=0)in vec3 aP;layout(location=1)in vec4 aN;layout(location=2)in vec4 aC;layout(location=3)in vec2 aUv;layout(location=4)in vec4 aM;
uniform mat4 uVp;out vec3 vP,vN,vC;out vec2 vUv;flat out ivec2 vM;
void main(){vP=aP;vN=aN.xyz;vC=aC.rgb*aC.rgb;vUv=aUv;vM=ivec2(aM.xy+.5);gl_Position=uVp*vec4(aP,1.);}
)";
// Walls: masonry with weathering, windows set back into the wall with rooms behind them and the sky in the glass.
static const char* CITY_F = R"(
in vec3 vP,vN,vC;in vec2 vUv;flat in ivec2 vM;out vec4 o;vec2 iw;
float bx(vec2 p,vec2 a,vec2 b){vec2 s=clamp((p-a)*iw+.5,0.,1.)*clamp((b-p)*iw+.5,0.,1.);return s.x*s.y;}
void main(){vec3 n=normalize(vN),c=vC,v=vP-uEye;float dist=length(v);v/=dist;int m=vM.x;vec3 glow=vec3(0.),add=vec3(0.);vec3 bump=vec3(0.);float ao=1.,gloss=.1,lit_=1.;
 vec2 at=abs(n.y)>.5?vP.xz:vec2(abs(n.x)>.5?vP.z+vP.x*.37:vP.x+vP.z*.37,vP.y);vec2 big=patches(at);float grime=clamp(big.x+.5,0.,1.),gr=fine(at);
#ifdef WALL
 {
  bool zx=abs(n.x)>.5;float along=zx?vP.z:vP.x,vt=zx?v.z:v.x,vn=max(-dot(v,n),.12);vec2 st=vec2(along,vP.y),id=floor(vUv),f=vUv-id,w=clamp(fwidth(vUv)*uKeen,.001,.5);iw=.5/w;
  float seed=float(vM.y),wm=max(w.x,w.y),r=h21(id+seed*7.13),r2=fract(r*57.31),near=1.-smoothstep(.10,.38,wm),fine=1.-smoothstep(.030,.085,wm);bool shop=id.y<.5&&m!=1;
  vec2 a,b;if(shop){a=vec2(.06,.10);b=vec2(.94,.70);}else if(m==1){a=vec2(.026,.19);b=vec2(.974,.985);}else if(m==2){a=vec2(.24,.24);b=vec2(.76,.82);}else if(m==3){a=vec2(.31,.24);b=vec2(.69,.80);}else{a=vec2(.02,.36);b=vec2(.98,.88);}
  vec4 tx=m==1?vec4(.36,.5,.5,.5):m==3?surf(st*vec2(.345,.513),0.,big.y+.5):m==4?texture(uSurf,vec3(st*.4,7.)):surf(st*.19,1.,big.y+.5);
  vec3 wall=c*(.42+1.15*tx.r);if(m==3)wall=mix(vec3(.30,.27,.235)*(.6+.8*tx.r),wall,tx.b);
  float streak=texture(uNoise,vec2(along*.11,vP.y*.011)).g;wall*=(1.-.34*smoothstep(.50,.82,streak)*(1.-.5*tx.g))*(.86+.26*grime);
  if(m!=1&&fine>0.){if(!shop&&m!=4)wall=mix(wall,mix(vec3(.46,.43,.38),c,.35)*(.75+.5*tx.r),max(bx(f,vec2(a.x-.05,a.y-.055),vec2(b.x+.05,a.y)),bx(f,vec2(a.x-.05,b.y),vec2(b.x+.05,b.y+.055)))*fine);wall*=1.-.34*bx(f,vec2(a.x-.04,a.y-.16),vec2(b.x+.04,a.y-.055))*fine;}
  if(shop&&r2>.25){float aw=bx(f,vec2(.03,.70),vec2(.97,.90));vec3 ac=r<.33?vec3(.20,.055,.045):r<.66?vec3(.045,.10,.085):vec3(.16,.13,.09);wall=mix(wall,ac*(.75+(f.y-.7)*2.5),aw);if(uLights>.01)glow+=ac*2.2*aw*uLights*bx(f,vec2(.2,.76),vec2(.8,.85))*near;}
  if(m!=1&&m!=3&&m!=4){vec3 r_=relief(st*.19,0.,big);wall*=mix(.42,1.,r_.z);bump=(zx?vec3(0.,r_.y,r_.x):vec3(r_.xy,0.))*.9;}
  wall=mottle(wall,big,gr*1.6,.80);
  // The glass sits back from the wall: shift it by the view angle and shade the reveal that shows.
  vec2 slope=vec2(vt,v.y)/vn,size=vec2(m==1?2.2:m==4?4.2:2.7,3.2),f2=f+slope*((m==1?.07:.22)*fine)/size;float hole=bx(f,a,b),pane=hole;if(fine>0.)pane*=bx(f2,a,b);
  float fk=smoothstep(.22,.5,wm);if(fk>0.){float avg=(b.x-a.x)*(b.y-a.y);hole=mix(hole,avg,fk);pane=mix(pane,avg*.94,fk);}float reveal=clamp(hole-pane,0.,1.);c=wall*(1.-.45*reveal);
  if(pane>.004){float bar=0.;if(fine>0.){float my=mix(a.y,b.y,.55);bar=1.-bx(f2,a+vec2(.030,.022),b-vec2(.030,.022));if(m!=1){bar=max(bar,bx(f2,vec2(.487,a.y),vec2(.513,b.y)));if(!shop)bar=max(bar,bx(f2,vec2(a.x,my-.010),vec2(b.x,my+.010)));}bar*=pane*fine;}
   vec3 rd=reflect(v,n+vec3(r-.5,r2-.5,r-r2)*.022*near);float fr=1.-vn;fr*=fr;fr=.07+.78*fr*fr;if(m==1)fr+=.31;else fr+=.03;
   // What the glass mirrors: sky above, the block across the street below.
   float ang=rd.x/(abs(rd.z)+.15)*3.1+rd.z*2.7+seed,sil=.10+.42*fract(floor(ang)*.6180+seed*.317),over=smoothstep(sil-.015,sil+.015,rd.y+(grime-.5)*.02),q=max(dot(rd,uSun),0.),q4=q*q*q*q;
   vec3 mir=mix(mix(uHor,uAmb,.4)*(fract(ang*5.)>.45&&fract(rd.y*26.)>.4?.36:.20),mix(uHor,uZen,1.-exp(-max(rd.y,0.)*3.4))+uSunCol*q4*(.07+.16*q4*q4),over);
   // A room behind the glass.
   vec3 room=vec3(.05);if(fine>0.){vec2 rs=b-a,p=(f2-a)/rs;vec3 d=vec3(slope/size/rs,.42);d.xy+=vec2(d.x<0.?-.002:.002,d.y<0.?-.002:.002);vec2 tt=(vec2(d.x>0.?1.25:-.25,d.y>0.?1.08:-.12)-p)/d.xy;float t=min(min(tt.x,tt.y),2.381),hz=t*.42;vec2 hp=p+d.xy*t;
     float wl=t>2.38?1.:t==tt.x?.72:d.y>0.?1.25:.42;if(t>2.38&&hp.y<.30+.22*fract(floor(hp.x*3.)*.618+r*7.))wl*=.45;room=mix(vec3(.30,.27,.23),vec3(.20,.24,.27),r2)*wl*(1.-.45*hz);if(r>.62&&p.y>mix(.9,.35,r2))room=mix(room,vec3(.42,.40,.36)*(fract(p.y*14.)>.5?1.:.8),.8);room=mix(vec3(.05),room,fine);}
   float clear=pane*(1.-bar);if(uLights>.01&&fract(r*191.7)>1.-uLights*(shop?.95:.40))glow+=clear*room*(r>.80?vec3(.80,.90,1.):vec3(1.,.66,.36))*smoothstep(0.,.3,uLights)*(shop?3.6:2.5);
   add=mix(room*(uAmb*.22+.02)+(m==1?c*.16:vec3(.012))*(uAmb+uSunCol*.2),mir,min(fr,.92))*clear;if(q>.95)add+=uSunCol*pow(q,220.)*3.*clear;
   c=mix(c,m==1?vC*.44+.03:fract(seed*.37)>.5?vec3(.38,.37,.34):vec3(.10,.096,.088),bar);lit_=1.-clear;}
  ao=mix(.58,1.,smoothstep(0.,16.,vP.y))*(1.-.20*reveal);
 }
#else
 if(m==5){
  const float P=84.;vec2 q=vP.xz/P;vec2 d=(fract(q+.5)-.5)*P,ad=abs(d);float fw=max(dist*.0012,.02);
  bool out_=max(abs(vP.x),abs(vP.z))>505.+11.;vec4 tx=surf(vP.xz*.155,2.,big.y+.5);float wear=texture(uNoise,vP.xz*.11).r;c=vec3(.145,.143,.142)*(.35+1.35*tx.r)*(.78+.44*grime);gloss=tx.a;vec3 r_=relief(vP.xz*.155,1.,big);bump=vec3(r_.x,0.,r_.y);
  if(!out_){float inter=step(ad.x,11.)*step(ad.y,11.);vec3 paint=vec3(.58,.57,.53);float vis=1.-smoothstep(160.,320.,dist);
   for(int i=0;i<2;i++){float a=i==0?ad.x:ad.y,b=i==0?ad.y:ad.x,l=i==0?vP.z:vP.x;if(a<11.&&inter<.5){c*=1.-.16*(smoothstep(.9,.2,abs(a-1.25))+smoothstep(.9,.2,abs(a-2.9)))*step(a,3.7);
     float dash=smoothstep(.5-.02,.5+.02,abs(fract(l/6.)-.5)*2.);float s=(1.-smoothstep(.07,.07+fw,abs(a-3.7)))*dash;s=max(s,(1.-smoothstep(.06,.06+fw,abs(a-.16)))*1.);
     float cw=step(b,16.)*step(12.2,b)*smoothstep(.2,.3,abs(fract(a/1.3)-.5));cw*=step(a,7.6);s=max(s,cw);
     vec3 pc=a<.4&&cw<.5?vec3(.55,.36,.08):paint;c=mix(c,pc*(.55+.6*tx.r),s*vis*smoothstep(.22,.55,wear+.12));c*=1.-.30*smoothstep(9.6,11.,a);}}
   vec2 mh=abs(fract(vP.xz/vec2(21.,28.)+.25)-.5)*vec2(21.,28.);float md=length(mh);c=mix(c,vec3(.055)*(1.+.5*step(.5,fract(atan(mh.x,mh.y)*3.))),(1.-smoothstep(.40,.40+fw,md))*vis);
   }else c=vec3(.30,.285,.26)*(.45+1.1*tx.r)*(.8+.3*grime);
  c*=mix(.34,1.,r_.z);gloss*=r_.z;ao=.90;
 }else if(m==6){vec4 tx=surf(vP.xz*.28,4.,big.y+.5);c=mix(c,vec3(dot(c,vec3(.33))),.3)*(.32+1.22*tx.r)*(.66+.44*grime);c*=mix(.74,1.04,smoothstep(.36,.60,texture(uNoise,vP.xz*.013).g));vec2 sm=abs(fract(vP.xz/vec2(7.,3.6))-.5);c*=1.-.18*smoothstep(.485,.497,max(sm.x,sm.y))*(1.-smoothstep(40.,90.,dist));vec3 r_=relief(vP.xz*.149,0.,big);c*=mix(.55,1.,r_.z);bump=vec3(r_.x,0.,r_.y)*.8;}
 else if(m==9){vec4 tx=surf(vP.xz*.167,3.,big.y+.5);c=mix(c,vec3(.34,.33,.31),.55)*(.30+1.32*tx.r)*(.82+.32*grime);ao=.94;gloss=tx.a;vec3 r_=relief(vP.xz*.167,0.,big);c*=mix(.52,1.,r_.z);bump=vec3(r_.x,0.,r_.y)*.75;}
 else if(m==7){vec4 tx=surf(vP.xz*.27,5.,big.y+.5);c=mix(vec3(.085,.135,.040),vec3(.17,.165,.062),tx.b*.7+grime*.25)*(.40+1.35*tx.r);}
 else if(m==10){vec3 a=texture(uGrain,vP*.16).rgb,b=texture(uGrain,vP*.47+.3).rgb;float k=clamp(a.g*.5+b.g*.7-.1,0.,1.);c*=.30+1.45*k;c=mix(c,c*vec3(1.35,1.15,.6),b.b*.35);ao=.35+.80*k;n=normalize(n+(vec3(a.b,b.b,b.g)-.5)*1.2);}
 else if(m==8){glow=c*uLights*2.6;}
 else{vec2 st=abs(n.y)>.5?vP.xz:vec2(abs(n.x)>.5?vP.z:vP.x,vP.y);vec4 tx=surf(st*.21,1.,big.y+.5);float streak=texture(uNoise,vec2((st.x+st.y*.0)*.17,vP.y*.02)).g;c*=(.45+1.08*tx.r)*(.80+.36*grime);if(abs(n.y)<.5)c*=1.-.26*smoothstep(.5,.8,streak);gloss=.16;vec3 r_=relief(st*.21,0.,big);c*=mix(.42,1.,r_.z);bump=(abs(n.y)>.5?vec3(r_.x,0.,r_.y):abs(n.x)>.5?vec3(0.,r_.y,r_.x):vec3(r_.xy,0.))*.9;}
 if(m!=8&&m!=10)c=mottle(c,big,gr*1.7,m==5?.60:.75);
#endif

 float refl=0.;vec3 n0=n;n=normalize(n+bump*lit_);float d_=dot(n,uSun),nl=max(d_,0.);if(m==10)nl=nl*.65+.28;float sh=nl>.001?shade(vP,normalize(vN)):0.;
 vec3 amb=mix(uHor*.30+uAmb*.30+uSunCol*.045,uAmb,n.y*.5+.5)*ao;amb*=max(1.+1.1*dot(n-n0,normalize(vec3(uSun.x,.25,uSun.z))),.3); // in the shade the brighter side of the sky picks out the edges
 vec3 col=c*(uSunCol*nl*sh+amb);
#ifdef WALL
 col=col*lit_+add*(.35+.65*max(sh,.55));refl=(1.-lit_)*(.20+.70*pow(1.-max(dot(-v,normalize(vN)),0.),2.));
#else
 if(m==5||m==9){float fr=pow(1.-max(dot(-v,normalize(vN)),0.),3.),wet=smoothstep(uLights>.01?.50:.60,uLights>.01?.62:.68,texture(uNoise,vP.xz*.031).g)*(m==5?1.:.6);c*=1.-.45*wet;col*=1.-.35*wet;refl=wet*(.16+.64*fr)+gloss*fr*.25;if(wet>.01)col+=mix(uHor,uZen,.4)*wet*(.03+.30*fr);}
 else if(m!=8&&m!=7&&m!=10)refl=gloss*.12*pow(1.-max(dot(-v,normalize(vN)),0.),3.);
 vec3 hv=normalize(uSun-v);float sp=max(dot(n,hv),0.);sp*=sp;sp*=sp;sp*=sp;col+=uSunCol*sh*sp*sp*sp*gloss*.35;
#endif
 if(uLights>.01&&vP.y<14.&&m!=8){vec2 b=(fract(vP.xz/84.+.5)-.5)*84.;vec2 e=abs(abs(b)-11.);float lp=exp(-min(e.x,e.y)*.20)*exp(-vP.y*.2);float spot=.45+.55*smoothstep(.9,.1,abs(fract((e.x<e.y?vP.z:vP.x)/28.+.15)-.5)*2.);col+=c*vec3(1.,.64,.34)*lp*spot*uLights*1.5;}
 col+=glow;o=tone(fogit(col,vP));o.a=refl;}
)";
static const char* DEPTH_V = "layout(location=0)in vec3 aP;uniform mat4 uVp;void main(){gl_Position=uVp*vec4(aP,1.);}";
static const char* DEPTH_F = "void main(){}";
// Indoors: surfaces carry the lamp light worked out when the room was built; the sun still comes through the windows.
static const char* ROOMD_V = "layout(location=0)in vec3 aP;uniform mat4 uVp,uM;void main(){gl_Position=uVp*(uM*vec4(aP,1.));}";
static const char* ROOM_V = "layout(location=0)in vec3 aP;layout(location=1)in vec4 aN;layout(location=2)in vec4 aC;layout(location=3)in vec2 aUv;layout(location=4)in vec4 aM;layout(location=5)in vec4 aL;uniform mat4 uVp,uM;uniform vec4 uSelf;uniform vec3 uO;out vec3 vP,vN,vC,vL,vQ;out vec2 vUv;out float vG;flat out ivec2 vM;void main(){vec4 p=uM*vec4(aP,1.);vP=p.xyz;vN=mat3(uM)*aN.xyz;vC=aC.rgb*aC.rgb;vG=aC.a;vQ=aP-uO;vUv=aUv;vM=ivec2(aM.xy+.5);vL=uSelf.w>0.?uSelf.rgb*(.66+.34*normalize(vN).y):aL.rgb*aL.rgb*4.;gl_Position=uVp*p;}";
static const char* ROOM_F = R"(
in vec3 vP,vN,vC,vL,vQ;in vec2 vUv;in float vG;flat in ivec2 vM;out vec4 o;
uniform vec3 uLamp[3],uLampC[3],uTint;uniform vec4 uFeet[4];uniform float uSunny,uGlow;
void main(){vec3 n=normalize(vN),v=normalize(vP-uEye),c=vC,em=vec3(0.);float gl=vG;int m=vM.x;float seed=float(vM.y);
 if(m==7){if(vG<.25){float f=abs(dot(v,n));vec2 q=vec2(atan(n.x,n.z)*.55,vQ.y*.30);float s=texture(uNoise,q-vec2(0.,uClock*.012)).r,t=texture(uNoise,q*3.3+vec2(uClock*.006,0.)).g;o=tone(c*vG*(.5+5.5*s*s)*(.16+1.05*f*f)*(.55+.8*t)+vL*.05);return;}o=tone(c*vG*5.+c*.12);return;}
 if(m==8){vec3 s=skyc(v);float e=v.y/max(length(v.xz),.05),az=atan(v.x,v.z)+seed*.05;
  for(int i=0;i<3;i++){float w=i==0?19.:i==1?11.:6.,a=az*w+float(i)*3.7,k=floor(a),r=h21(vec2(k,seed+float(i)*9.)),h=i==0?-.02+.24*r*r:i==1?-.10+.26*r:-.34+.36*r,x=fract(a),ed=.10+.22*h21(vec2(k,31.+float(i)));float in_=smoothstep(ed*.5-.01,ed*.5+.01,x)*smoothstep(1.005-ed*.5,.985-ed*.5,x)*smoothstep(h+.003,h-.003,e);
   vec3 b=mix(uAmb*.30+vec3(.012),uHor*.62,i==0?.80:i==1?.46:.16)*(.82+.36*h21(vec2(k,5.)));vec2 g=vec2(x*(i==2?13.:i==1?9.:6.),(h-e)*(i==2?46.:i==1?80.:130.));float id=h21(floor(g)+k),pane=step(.28,fract(g.x))*step(.34,fract(g.y))*step(.6,g.y);b=mix(b,b*.62+uHor*.10*id,pane*(i==0?.35:.8));b+=vec3(1.,.70,.36)*pane*step(.62,id)*uLights*(i==0?.35:.8);s=mix(s,b,in_);}
  float str=texture(uNoise,vUv*.6).r;s=s*(.93+.12*str)+vL*.02;o=tone(s*.92);return;}
 if(m==10){vec2 q=vUv;float r=floor(q.y*15.),l=h21(vec2(r,seed+floor(uClock*.4))),t=step(.18,fract(q.y*15.))*step(.10,q.x)*step(q.x,.16+l*.72)*step(.22,h21(vec2(floor(q.x*34.),r+seed)))*step(q.y,.92);float gx=step(.86,l)*step(abs(fract(q.y*15.)-.5),.32)*step(q.x,.1+l*.5);em=c*(.10+.95*t+.5*gx)*vG*2.4*(.94+.06*sin(q.y*300.));o=tone(em+vec3(.01));return;}
 if(m==0){float a=texture(uSurf,vec3(vUv*.5,1.)).r,b=texture(uNoise,vUv*.11+seed*.03).r,w=texture(uNoise,vUv*vec2(.5,.07)).g;c*=(.86+.22*a)*(.84+.28*b)*(1.-.10*smoothstep(.55,.85,w));}
 else if(m==1){float b=floor(vUv.x/.145),off=h21(vec2(b,3.))*3.,e=floor((vUv.y+off)/1.5),t=h21(vec2(b,e));vec2 f=vec2(fract(vUv.x/.145),fract((vUv.y+off)/1.5));float g=texture(uNoise,vec2(vUv.x*1.9+t*5.,vUv.y*.16+t)).r,g2=texture(uNoise,vec2(vUv.x*7.+t,vUv.y*.35)).g;c*=(.72+.46*t)*(.60+.46*g+.36*g2);float wx=fwidth(vUv.x/.145),wy=fwidth(vUv.y/1.5),gap=1.-(1.-smoothstep(0.,max(.035,wx*1.4),min(f.x,1.-f.x))*smoothstep(0.,max(.0035,wy*1.4),min(f.y,1.-f.y)))*min(1.,.06/max(wx,.001));c*=mix(.30,1.,gap);gl*=(.55+.7*g)*gap;}
 else if(m==13){float a=texture(uNoise,vec2(vQ.x*.9+vQ.z*.9,vQ.y*.11)*2.2+seed*.013).r,b=texture(uNoise,vec2((vQ.x+vQ.z)*6.,vQ.y*.5+(vQ.x-vQ.z)*.22)+seed*.02).g;c*=.60+.38*a+.42*b;}
 else if(m==2){bool fl=abs(n.y)>.5;vec2 z=fl?vec2(.30):vec2(.21,.105),q=vUv/z,w=fwidth(q);if(!fl)q.x+=.5*floor(q.y);vec2 f=abs(fract(q)-.5),hw=.5-vec2(.0028)/z,e=smoothstep(hw-w,hw+w*.6,f)*min(vec2(1.),vec2(.0075)/z/max(w,vec2(.001)));float r=max(e.x,e.y),t=h21(floor(q)),d=texture(uNoise,vUv*.23).r;c=mix(c*(.90+.15*t)*(.82+.30*d),c*.22+vec3(.02),r*.85);gl*=1.-r;gl*=.7+.5*d;n=normalize(n+vec3(t-.5,0.,h21(floor(q)+3.)-.5)*.018*(1.-r));}
 else if(m==3){vec4 g=texture(uGrain,vQ*11.),b=texture(uGrain,vQ*1.1);c*=(.66+.62*g.r)*(.80+.40*b.b);gl=0.;}
 else if(m==4){vec4 g=texture(uGrain,vQ*3.);c*=.90+.18*g.b;}
 else if(m==5){vec4 g=texture(uGrain,vQ*2.3);float w=texture(uGrain,vQ*.9).b;float k=texture(uGrain,vQ*9.).a;c*=(.88+.10*g.a+.10*k)*(.74+.46*w);gl*=.75+.5*w;}
 else if(m==6){vec2 q=vUv;float r=floor(q.y*17.),k=h21(vec2(floor(q.x*26.),r+seed)),e=.55+.4*h21(vec2(r,seed));float t=step(.42,fract(q.y*17.))*step(.12,q.x)*step(q.x,e)*step(.16,k)*step(q.y,.84)*step(.10,q.y),hd=step(.86,q.y)*step(q.y,.915)*step(.12,q.x)*step(q.x,.62);c*=.90+.14*texture(uNoise,q*.6).r;c=mix(c,vec3(.05,.05,.07),max(t*.62,hd*.85));}
 else if(m==9){vec4 t=texture(uSurf,vec3(vUv*.36,1.));float b=texture(uNoise,vUv*.07).r,k=texture(uNoise,vUv*.9).g;c*=(.52+.80*t.r)*(.66+.54*b)*(.90+.18*k);vec2 j=abs(fract(vUv/3.4)-.5);if(abs(n.y)>.5)c*=1.-.45*smoothstep(.4965,.4985,max(j.x,j.y));gl*=.5+b;}
 else if(m==11){float s=smoothstep(.40,.44,abs(fract(vUv.x/.22)-.5)),l=smoothstep(.485,.495,abs(fract(vUv.x/.055)-.5));vec2 q=vec2(fract(vUv.x/.22)-.5,fract(vUv.y/.30)-.5);float w=1.-smoothstep(.10,.13,abs(q.x)*1.4+abs(q.y)*.6);c*=(.90+.16*s-.05*l)*(1.-.16*w)*(.84+.28*texture(uNoise,vUv*.12).r);}
 else if(m==12){vec4 t=texture(uSurf,vec3(vUv*vec2(.55,.55),0.));float b=texture(uNoise,vUv*.09).r;c*=(.42+1.05*t.r)*(.72+.46*b);gl*=t.a;}
 else if(m==14){vec2 q=fract(vUv);vec2 p=q-vec2(.5,.62);float a=step(.42,fract(vUv.x))*0.;float h=smoothstep(.135,.120,length(p*vec2(1.,.85))),b=smoothstep(.30,.27,length((q-vec2(.5,.16))*vec2(1.,.75)));float s=texture(uNoise,vUv*.35+c.xy).r;c=mix(c*(.65+.7*s)*(1.1-.5*q.y),c*.22,max(h,b)*step(.5,fract(seed*.37+c.x*9.))+a);c*=smoothstep(0.,.04,q.x)*smoothstep(1.,.96,q.x)*.3+.7;}
 c=mottle3(c,vQ+seed*.37,m==6?.35:.85);
 vec3 L=vL;if(n.y>.5)for(int i=0;i<4;i++){vec3 d=vP-uFeet[i].xyz;d.y*=2.;L*=1.-uFeet[i].w*.62*exp(-dot(d,d)*5.5);}
 vec3 col=c*L;float ndv=max(dot(-v,n),0.);
 if(uSunny>.5){float nl=dot(n,uSun);if(nl>0.){float s=shade(vP,n);col+=c*uSunCol*nl*s*.9;}}
 if(gl>.02){float b=dot(L,vec3(.33)),sp=0.;vec3 sc=vec3(0.);for(int i=0;i<3;i++){vec3 l=uLamp[i]-vP;float d2=dot(l,l);vec3 hv=normalize(l*inversesqrt(d2)-v);float s=max(dot(n,hv),0.);s=pow(s,mix(14.,130.,gl*gl));sc+=uLampC[i]*(s/(d2+1.2));sp+=s;}col+=(m==5?c*2.:vec3(1.))*sc*gl*min(b*3.,1.)*(.25+gl*1.1);col+=L*gl*(.05+.55*pow(1.-ndv,4.))*(m==5?c*1.6+.05:vec3(.55));}
 col+=uTint*uGlow*(.10+.90*pow(1.-ndv,2.));o=tone(col);if(gl>.02&&n.y>.5&&vQ.y<.05)o.a=min(gl*(.16+.75*pow(1.-ndv,3.)),.7);}
)";
#define SKIN "layout(location=0)in vec3 aP;layout(location=1)in vec4 aN;layout(location=2)in uvec4 aJ;layout(location=3)in uvec4 aX;uniform mat4 uVp;uniform mat4 uB[16];mat4 sk(){float w=float(aJ.z)/255.;return uB[aJ.x]*w+uB[aJ.y]*(1.-w);}\n" \
 "uniform vec3 uSway;uniform vec4 uHead;vec3 hang(vec3 p){float k=float(aX.w)/255.;if(k>0.){float a=k*k*(3.-2.*k);p+=uSway*a*(1.+.16*sin(aP.x*47.+1.)*sin(aP.z*39.+aP.x*21.));vec2 f=p.xz-uHead.xz;p.xz+=f/max(length(f),.02)*max(uSway.y,0.)*a*1.1;vec3 d=p-uHead.xyz;float l=length(d);if(l<uHead.w)p=uHead.xyz+d*(uHead.w/max(l,.001));}return p;}\n"
static const char* BODYD_V = SKIN "void main(){gl_Position=uVp*vec4(hang((sk()*vec4(aP,1.)).xyz),1.);}";
static const char* TWIN_V = SKIN "uniform vec3 uPal[8];uniform float uGlow;uniform mat4 uFlip;out vec3 vP,vN,vC,vB;out vec2 vA;flat out float vG;flat out int vM;void main(){mat4 m=sk();vec4 p=m*vec4(aP,1.);p.xyz=hang(p.xyz);p=uFlip*p;vP=p.xyz;vN=mat3(uFlip)*(mat3(m)*aN.xyz);vC=uPal[aJ.w];vB=aP;vA=vec2(aX.yz)/255.;vM=int(aX.x);vG=vM==7?uGlow:0.;gl_Position=uVp*p;}"; // the same figure on the far side of a mirror
static const char* BODY_V = SKIN "uniform vec3 uPal[8];uniform float uGlow;out vec3 vP,vN,vC,vB;out vec2 vA;flat out float vG;flat out int vM;void main(){mat4 m=sk();vec4 p=m*vec4(aP,1.);p.xyz=hang(p.xyz);vP=p.xyz;vN=mat3(m)*aN.xyz;vC=uPal[aJ.w];vB=aP;vA=vec2(aX.yz)/255.;vM=int(aX.x);vG=vM==7?uGlow:0.;gl_Position=uVp*p;}";
// People, robots and cars. Each material has its own weave or grain, sheen and reflection.
static const char* BODY_F = R"(
in vec3 vP,vN,vC,vB;in vec2 vA;flat in float vG;flat in int vM;out vec4 o;
// cloth, leather, paint, metal, glass, skin, hair, light, denim, rubber
const vec4 G[10]=vec4[10](vec4(1.,0.,.25,0.),vec4(0.,1.,.3,0.),vec4(0.,.0,.5,.12),vec4(0.,0.,.4,.8),vec4(0.),vec4(0.,.25,.35,0.),vec4(0.,0.,.2,1.),vec4(0.),vec4(.75,0.,.6,.3),vec4(.35,.55,.2,0.));
const vec4 S[10]=vec4[10](vec4(.15,.0003,14.,.10),vec4(.10,.0003,26.,.22),vec4(.10,.0000,80.,.55),vec4(.24,.0002,46.,1.1),vec4(0.,0.,320.,2.6),vec4(.035,.0001,18.,.13),vec4(.46,.0004,9.,.055),vec4(0.,0.,10.,0.),vec4(.26,.0006,9.,.05),vec4(.12,.0004,26.,.22)); // contrast, bump, gloss, sheen
const float R[10]=float[10](.015,.05,.17,.62,.16,.025,.03,0.,.01,.05);
uniform vec3 uFill,uKey,uKeyC;void main(){vec3 n=normalize(vN),v=normalize(vP-uEye),c=vC;vec4 s=S[vM];float open=vM==6?mix(1.,vA.x,.55):vA.x,edge=vA.y;
#ifdef PLAINBODY
 vec4 g=vec4(.5);float h=.5,big=.5;
#else
 vec3 gu=vB*(vM==0?74.:vM==8?62.:vM==5?46.:vM==1?26.:15.);if(vM==6)gu=vec3(vB.x*58.,vB.y*9.,vB.z*34.);float far=smoothstep(.55,.06,max(length(dFdx(gu)),length(dFdy(gu)))*12.);vec4 g=texture(uGrain,gu);float h=dot(g,G[vM])/max(dot(G[vM],vec4(1.)),.01),big=texture(uGrain,vB*1.7+.3).b;
 if(vM==0||vM==8||vM==1){float w=texture(uGrain,vB*vec3(7.,3.6,7.)+.17).b+.5*texture(uGrain,vB*vec3(15.,9.,15.)).b;h+=w*(vM==1?.7:3.2);}
 if(s.y>0.){vec3 dx=dFdx(vP),dy=dFdy(vP);float hx=dFdx(h),hy=dFdy(h);vec3 r1=cross(dy,n),r2=cross(n,dx);float det=dot(dx,r1);n=normalize(abs(det)*n-s.y*(vM==0||vM==8?3.2:vM==5?1.6:4.)*(.15+.85*far)*sign(det)*(hx*r1+hy*r2)+n*1e-9);}
#endif
 c*=1.+s.x*(dot(g,G[vM])/max(dot(G[vM],vec4(1.)),.01)-.5)*2.;c*=vM==4?1.:mix(vM==2?.90:.89,vM==2?1.03:1.05,smoothstep(.25,.62,big+(g.b-.5)*.35));
 if(vM!=4&&vM!=7)c=mottle3(c,vB*1.9,vM==5?.22:vM==6?.35:vM==2?.42:.60);
 if(vM==5){
#ifndef PLAINBODY
  c*=mix(vec3(1.05,.95,.92),vec3(.97,1.01,1.01),smoothstep(.3,.65,texture(uGrain,vB*4.3).b));
#endif
  float t=edge*2.-1.;c=t>0.?mix(c,c*vec3(.90,.58,.55),t):mix(c,c*vec3(.22,.20,.21),-t);}
 if(vM==2||vM==3||vM==1){float worn=smoothstep(.60,.86,edge+(g.b-.5)*.35);c=mix(c,c*1.15+vec3(.10,.10,.095)*(vM==1?.35:1.),worn*.55);c*=mix(.55,1.,smoothstep(.10,.44,edge));}
 float d=dot(n,uSun),nl=max(d,0.);if(vM==5)nl=max((d+.28)/1.28,0.);if(vM==6)nl=max((d+.2)/1.2,0.);float sh=nl>.001?shade(vP,normalize(vN)):0.;sh*=smoothstep(.10,.55,open);
 vec3 amb=mix(uHor*.26+uAmb*.26+uSunCol*.05,uAmb,n.y*.5+.5)*open*open;float ndv=max(dot(-v,n),0.);
 vec3 lo=c*(uSunCol*nl*sh+amb);if(vM==5)lo+=c*vec3(.55,.16,.09)*uSunCol*sh*smoothstep(.0,.25,nl)*smoothstep(.45,.10,nl)*.35;
 vec3 hv=normalize(uSun-v);float sp=pow(max(dot(n,hv),0.),s.z)*s.w;if(vM==6)sp=pow(1.-abs(dot(normalize(vec3(0.,1.,0.)+n*(h-.5)*.6),hv)),2.)*.0+sp;vec3 tint=vM==3?mix(vec3(1.),c*2.2,.7):vec3(1.);
 vec3 r=reflect(v,n);float fr=pow(1.-ndv,5.);vec3 env=uPen.x<300.?around(r,.25):mirror(r,vP,vM==4?.02:vM==3?.14:vM==2?.16:.55);float k=R[vM];float mir=k+(1.-k)*fr*(vM==4?.9:vM==2||vM==3?.75:vM==1||vM==9?.30:.12);mir*=open;
 vec3 col=vM==3?lo*.45:vM==4?lo*.75+c*.10*uAmb:lo;col=mix(col,env*tint,mir)+uSunCol*sp*sh*tint;
col+=c*uKeyC*(max(dot(n,uKey),0.)+pow(max(dot(n,normalize(uKey-v)),0.),s.z)*s.w*1.5)*open;col+=c*uFill*(.25+.75*ndv)*open; // scenes: a soft light from the camera side
 float rim=pow(1.-ndv,3.);col+=(uHor*.34+uAmb*.22)*rim*open*(.35+.65*smoothstep(-.3,.7,n.y))*(c*.6+.10);
 col+=c*vec3(1.,.64,.36)*uLights*.40*exp(-vP.y*.05)*open;col+=c*vec3(.26,.30,.42)*max(uLights-.6,0.)*open;
 o=tone(fogit(col+vC*vG*1.25,vP));}
)";
#define CARV "layout(location=0)in vec3 aP;layout(location=1)in vec4 aN;layout(location=2)in vec4 aC;layout(location=5)in vec4 iP;layout(location=6)in vec4 iC;uniform mat4 uVp;vec3 rt(vec3 p){float s=sin(iP.w),c=cos(iP.w);return vec3(p.x*c+p.z*s,p.y,-p.x*s+p.z*c);}\n"
static const char* CARD_V = CARV "void main(){vec3 p=aP;if(iC.w>.5&&iC.w<1.5&&p.y>1.)p.y*=1.35;gl_Position=uVp*vec4(rt(p)+iP.xyz,1.);}";
static const char* CAR_V = CARV "uniform float uLights;out vec3 vP,vN,vC,vB;out vec2 vA;flat out float vG;flat out int vM;void main(){vec3 p=aP;if(iC.w>.5&&iC.w<1.5&&p.y>1.)p.y*=1.35;vP=rt(p)+iP.xyz;vN=rt(aN.xyz);vC=aC.a<.4?iC.rgb:aC.rgb;vB=p*.3+iC.rgb*5.;vA=vec2(mix(.45,1.,smoothstep(.1,.9,p.y)),.5);vG=aC.a>.9?uLights*1.2+.08:0.;vM=aC.a<.4?2:aC.a<.6?4:aC.a>.9?7:aC.a>.75?3:9;gl_Position=uVp*vec4(vP,1.);}";
static const char* WATER_V = "uniform mat4 uVp;uniform vec3 uEye;out vec3 vP;void main(){vec2 q=vec2(gl_VertexID&1,gl_VertexID>>1)*2.-1.;vP=vec3(q.x*3200.,-2.6,q.y*3200.);gl_Position=uVp*vec4(vP,1.);}";
static const char* WATER_F = R"(
in vec3 vP;out vec4 o;
void main(){vec3 v=vP-uEye;float d=length(v);v/=d;float t=uClock;vec2 a=texture(uNoise,vP.xz*.0125+t*.010).rg-.5,b=texture(uNoise,vP.zx*.051-t*.018).rg-.5,e=texture(uNoise,vP.xz*.19+t*.03).rg-.5;
 float near=1.-smoothstep(60.,700.,d);vec2 w=a*.13+b*.22*near+e*.16*near*near;vec3 n=normalize(vec3(w.x,1.,w.y));float f=.03+.97*pow(1.-max(dot(-v,n),0.),5.);vec3 r=reflect(v,n);r.y=abs(r.y);
 vec3 deep=vec3(.018,.060,.072)*(uAmb*1.6+uSunCol*.35)+vec3(.02,.06,.06)*max(w.x,0.)*uSunCol;vec3 c=mix(deep,skyc(r),clamp(f,0.,.9));c+=uSunCol*pow(max(dot(r,uSun),0.),180.)*2.2;o=tone(fogit(c,vP));}
)";
static const char* FULL_V = "out vec2 vUv;void main(){vUv=vec2(gl_VertexID&1,gl_VertexID>>1)*2.;gl_Position=vec4(vUv*2.-1.,1.,1.);}";
static const char* SKY_F = R"(
in vec2 vUv;out vec4 o;uniform vec3 uF,uR,uU;uniform vec2 uTan;
void main(){vec2 p=vUv*2.-1.;vec3 d=normalize(uF+uR*p.x*uTan.x+uU*p.y*uTan.y);vec3 c=skyc(d);
 float s=dot(d,uSun);c+=uSunCol*4.*smoothstep(.99955,.9998,s)+uSunCol*.35*pow(max(s,0.),420.);
 if(d.y>.01){vec2 q=d.xz/(d.y+.20);vec2 dr=vec2(uClock*.0007,uClock*.0003);float n=texture(uNoise,q*.034+dr).r*.60+texture(uNoise,q*.095-dr*.6).g*.27+texture(uNoise,q*.31+dr*.4).r*.13;
  float n2=texture(uNoise,(q+uSun.xz*.55)*.034+dr).r*.62+texture(uNoise,(q+uSun.xz*.35)*.095-dr*.6).g*.38;float e=smoothstep(.015,.22,d.y),cl=smoothstep(.50,.72,n);float thick=smoothstep(.52,.86,n),inner=clamp(.5+(n-n2)*2.6,0.,1.);
  vec3 shadeC=uAmb*.62+uHor*.30,lit=uAmb*.55+uSunCol*.42+uHor*.15;vec3 cc=mix(shadeC,lit,inner*(1.-.45*thick));cc+=uSunCol*.30*pow(max(s,0.),14.)*(1.-thick);c=mix(c,cc,cl*e*.92);
  float ci=texture(uNoise,q*vec2(.05,.012)+dr*1.6).g;c=mix(c,lit,smoothstep(.56,.90,ci)*.20*e*(1.-cl));
  if(uLights>.6){vec2 g=floor(d.xz/(d.y+.4)*160.);float st=step(.9965,h21(g));c+=vec3(.7,.8,1.)*st*(1.-cl)*(uLights-.6)*1.3;}}
 o=tone(c);o.rgb+=(h21(gl_FragCoord.xy)-.5)*.007;}
)";
static const char* FX_V = "layout(location=0)in vec3 aP;layout(location=1)in vec4 aC;layout(location=2)in vec2 aUv;uniform mat4 uVp;out vec4 vC;out vec2 vUv;void main(){vC=aC;vUv=aUv;gl_Position=uVp*vec4(aP,1.);}";
static const char* FX_F = "in vec4 vC;in vec2 vUv;out vec4 o;void main(){float r=dot(vUv,vUv);float a=vC.a*(1.-smoothstep(.10,1.,r));o=vec4(vC.rgb,a);}";
static const char* UI_V = "layout(location=0)in vec2 aP;layout(location=1)in vec2 aUv;layout(location=2)in vec4 aC;out vec4 vC;out vec2 vUv;void main(){vC=aC;vUv=aUv;gl_Position=vec4(aP.x/960.-1.,1.-aP.y/540.,0.,1.);}";
static const char* UI_F = "in vec4 vC;in vec2 vUv;out vec4 o;uniform sampler2D uT;void main(){float a=1.;if(vUv.x>=0.){float d=texture(uT,vUv).r,w=max(fwidth(d)*.7,.004);a=smoothstep(.5-w,.5+w,d);}o=vec4(vC.rgb,vC.a*a);}";
static const char* DOWN_F = "in vec2 vUv;out vec4 o;uniform sampler2D uT;uniform vec2 uPx,uS;void main(){vec2 u=vUv*uS;vec3 c=(texture(uT,u+uPx*vec2(-1,-1)).rgb+texture(uT,u+uPx*vec2(1,-1)).rgb+texture(uT,u+uPx*vec2(-1,1)).rgb+texture(uT,u+uPx).rgb)*.25;float l=max(c.r,max(c.g,c.b));o=vec4(c*smoothstep(.82,1.,l),1.);}";
static const char* BLUR_F = "in vec2 vUv;out vec4 o;uniform sampler2D uT;uniform vec2 uPx,uS;void main(){vec2 u=vUv*uS;vec3 c=texture(uT,u).rgb*.227;c+=(texture(uT,u+uPx*1.385).rgb+texture(uT,u-uPx*1.385).rgb)*.316;c+=(texture(uT,u+uPx*3.23).rgb+texture(uT,u-uPx*3.23).rgb)*.0703;o=vec4(c,1.);}";
// Screen-space ambient occlusion at half size. Stored depth is linear across any flat surface, so the two ends of a pair
// average to the middle there; where they come out nearer, the surface folds inwards and gets less light.
static const char* AO_F = R"(
in vec2 vUv;out vec4 o;uniform highp sampler2D uD;uniform vec2 uS,uTan;uniform int uN;const float N=.15,F=3000.;
void main(){ivec2 at=ivec2(gl_FragCoord.xy)*2,size=textureSize(uD,0);float d=texelFetch(uD,at,0).r,z=N*F/(F-d*(F-N));if(z>170.){o=vec4(1.,0.,0.,1.);return;}
 ivec2 c=ivec2(gl_FragCoord.xy)&3;float j=float(((c.x*4+c.y)*7)&15)/16.,R=.85+z*.012,sum=0.,k=z*z/N;vec2 r=R/(2.*z*uTan);r*=min(1.,.11/r.y)*uS*vec2(size);ivec2 lim=ivec2(uS*vec2(size))-1;
 for(int i=0;i<uN;i++){float a=(float(i)+j)*2.618,l=(float(i)+.35+j*.6)/float(uN);l=.06+.94*l*l;ivec2 e=ivec2(round(vec2(cos(a),sin(a))*r*l)); // whole pixels both ways, or slanted surfaces would not cancel out
  ivec2 A=at+e,B=at-e;if(any(lessThan(min(A,B),ivec2(0)))||any(greaterThan(max(A,B),lim)))continue;float p=(d-texelFetch(uD,A,0).r)*k,q=(d-texelFetch(uD,B,0).r)*k,s=R*l;
  float in_=(p+q)*.5/s,near=max(p,q)/R;sum+=clamp((in_-.07)*1.25,0.,1.)*(1.-smoothstep(.8,1.7,near));}
 float a=1.-sum/float(uN);a=mix(a*(.45+.55*a),1.,smoothstep(70.,165.,z));o=vec4(a,1./(1.+z*.12),0.,1.);}
)";
static const char* AOB_F = "in vec2 vUv;out vec4 o;uniform sampler2D uT;uniform vec2 uPx,uS;void main(){vec2 u=vUv*uS,lim=uS-uPx;float g=texture(uT,u).g,s=0.,w=0.;for(int i=0;i<4;i++){vec2 t=texture(uT,min(u+uPx*(vec2(i&1,i>>1)*2.-1.5),lim)).rg;float k=1./(.02+abs(t.g-g));s+=t.r*k;w+=k;}o=vec4(s/w,g,0.,1.);}";
// Gathers several pictures into a larger one. Each is drawn a fraction of a pixel aside from the last, so together they hold more detail than one.
// Where the old picture no longer fits the new one (something moved, or came out from behind a wall), the old colours are pulled back to the new.
static const char* GATHER_F = R"(
in vec2 vUv;out vec4 o;uniform sampler2D uT,uH;uniform highp sampler2D uD;uniform vec2 uSize,uAside,uTan;uniform vec3 uEye,uF,uR,uU,uStep;uniform vec4 uHim;uniform mat4 uWas;uniform float uNew;
void main(){vec2 q=vUv*uSize+uAside,c=clamp(floor(q),vec2(0.),uSize-1.),e=c+.5-q;ivec2 i=ivec2(c),m=ivec2(uSize)-1,x=ivec2(1,0),y=ivec2(0,1);const float N=.15,F=3000.;
 vec3 a=texelFetch(uT,i,0).rgb,b=texelFetch(uT,min(i+x,m),0).rgb,d=texelFetch(uT,max(i-x,ivec2(0)),0).rgb,g=texelFetch(uT,min(i+y,m),0).rgb,h=texelFetch(uT,max(i-y,ivec2(0)),0).rgb;
 vec3 lo=min(a,min(min(b,d),min(g,h))),hi=max(a,max(max(b,d),max(g,h))),now=a+((e.x<0.?b:d)-a)*abs(e.x)+((e.y<0.?g:h)-a)*abs(e.y),t=hi-lo;float busy=max(t.r,max(t.g,t.b));a=clamp(a+(a*4.-b-d-g-h)*.15,lo-t*.1,hi+t*.1);
 float z=texelFetch(uD,i,0).r;if(busy>.07)z=min(z,min(min(texelFetch(uD,min(i+x,m),0).r,texelFetch(uD,max(i-x,ivec2(0)),0).r),min(texelFetch(uD,min(i+y,m),0).r,texelFetch(uD,max(i-y,ivec2(0)),0).r))); // an outline moves with whatever is in front
 z=N*F/(F-z*(F-N));vec2 s=vUv*2.-1.;vec3 p=uEye+(uF+uR*s.x*uTan.x+uU*s.y*uTan.y)*z;float k=.03+.17*exp(-dot(e,e)*4.);if(length(p-uHim.xyz)<uHim.w&&p.y>uHim.y-.94){p-=uStep;k=max(k,.4);} // he moves, and the ground under him does not; his limbs also move by themselves, so old pictures count for less
 vec4 w=uWas*vec4(p,1.);vec2 u=w.xy/w.w*.5+.5;if(uNew>.5||w.w<.1||any(lessThan(u,vec2(0.)))||any(greaterThan(u,vec2(1.)))){o=vec4(now,1.);return;}
 vec3 was=texture(uH,u).rgb;
 if(busy>.07){vec2 S=vec2(textureSize(uH,0)),j=u*S-.5,k=floor(j),f=j-k,r=1.-f,w0=-.5*f*r*r,w3=-.5*f*f*r,w2=((-1.5*f+2.)*f+.5)*f,v=1.-w0-w3;vec2 M=(k+.5+w2/v)/S,A=(k-.5)/S,B=(k+2.5)/S;
  float n0=v.x*v.y,n1=w0.x*v.y,n2=w3.x*v.y,n3=v.x*w0.y,n4=v.x*w3.y;was=(texture(uH,M).rgb*n0+texture(uH,vec2(A.x,M.y)).rgb*n1+texture(uH,vec2(B.x,M.y)).rgb*n2+texture(uH,vec2(M.x,A.y)).rgb*n3+texture(uH,vec2(M.x,B.y)).rgb*n4)/(n0+n1+n2+n3+n4);}
 vec3 fit=clamp(was,lo-t*.12-.008,hi+t*.12+.008);was=abs(was-fit);float wrong=smoothstep(.02,.14,max(was.r,max(was.g,was.b)));o=vec4(mix(mix(fit,mix(a,now,step(.39,k)),k),now,wrong),1.);} // where the old picture is wrong, the new one alone, blended smoothly
)";
static const char* COPY_F = "in vec2 vUv;out vec4 o;uniform sampler2D uT;uniform vec2 uS;void main(){o=vec4(texture(uT,min(vUv*uS,uS-vec2(.0004,.0007))).rgb,1.);}";
static const char* POST_F = R"(
in vec2 vUv;out vec4 o;uniform sampler2D uT,uB,uA;uniform float uAo;uniform float uCrisp;uniform float uBlur,uDim,uSat;uniform vec2 uS,uFx;uniform vec4 uFlash;
// Smooths stair-steps: find the direction of the edge from the corners' brightness, then blend along it. Everything that is not an edge, the grain of
// walls and cloth, is made a little crisper instead, with the same readings.
vec3 smoothed(vec2 u,vec2 lim,vec3 m){const vec3 L=vec3(.3,.59,.11);float a=dot(texture(uT,min(u+uFx*vec2(-.5,-.5),lim)).rgb,L),b=dot(texture(uT,min(u+uFx*vec2(.5,-.5),lim)).rgb,L),c=dot(texture(uT,min(u+uFx*vec2(-.5,.5),lim)).rgb,L),d=dot(texture(uT,min(u+uFx*vec2(.5,.5),lim)).rgb,L),e=dot(m,L);
 float lo=min(e,min(min(a,b),min(c,d))),hi=max(e,max(max(a,b),max(c,d)));float grain=e-(a+b+c+d)*.25;if(hi-lo<max(.03,hi*.10))return m+grain*uCrisp;
 vec2 g=vec2(c+d-a-b,a+c-b-d);g=vec2(g.x,-g.y);g*=1./(min(abs(g.x),abs(g.y))+max((a+b+c+d)*.03,.008));g=clamp(vec2(g.x,-g.y),-6.,6.)*uFx;
 vec3 p=.5*(texture(uT,min(u-g*.167,lim)).rgb+texture(uT,min(u+g*.167,lim)).rgb),q=p*.5+.25*(texture(uT,min(u-g*.5,lim)).rgb+texture(uT,min(u+g*.5,lim)).rgb);float k=dot(q,L);float back=clamp(k+grain*uCrisp*.2,lo,hi)-k;return k<lo||k>hi?p:q+back;}
void main(){vec2 p=vUv-.5;float r=dot(p,p);vec2 lim=uS-vec2(.0012,.002);vec3 c=texture(uT,min(vUv*uS,lim)).rgb;if(uFx.x>0.)c=smoothed(vUv*uS,lim,c);
 if(uBlur>.01){vec2 s=p*uBlur*r*r*.085;for(int i=1;i<4;i++)c+=texture(uT,min((vUv-s*float(i))*uS,lim)).rgb;c*=.25;}
 {float a=texture(uA,min(vUv*uS,lim)).r,b=dot(c,vec3(.3,.59,.11));a=mix(1.,a,uAo*(1.-.65*smoothstep(.45,.95,b)));c*=vec3(a,mix(a,1.,.03),mix(a,1.,.07));}
 c+=texture(uB,min(vUv*uS,uS-vec2(.004,.007))).rgb*.24;float l=dot(c,vec3(.3,.59,.11));c=mix(vec3(l),c,uSat);c=mix(c,c*c*(3.-2.*c),.14);c*=1.-r*.30;
 c=mix(c,uFlash.rgb,uFlash.a*smoothstep(.05,.5,r));o=vec4(c*(1.-uDim),1.);}
)";
