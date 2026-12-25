#pragma once
static const char* GL_HEAD = "#version 300 es\nprecision highp float;precision highp int;precision highp sampler2DShadow;\n";
// Shared by everything lit: sky colour, fog, two shadow maps.
static const char* GL_LIT = R"(
uniform vec3 uEye,uSun,uSunCol,uZen,uHor,uAmb;uniform float uFog,uLights,uExp,uClock;
uniform mat4 uFar,uNear;uniform sampler2DShadow uFarT,uNearT;uniform sampler2D uNoise;
vec3 skyc(vec3 d){float h=max(d.y,0.);vec3 c=mix(uHor,uZen,1.-exp(-h*3.2));float s=max(dot(d,uSun),0.);
 return c+uSunCol*(pow(s,6.)*.10+pow(s,60.)*.22);}
float shade(vec3 p,vec3 n){vec3 q=(uNear*vec4(p+n*.05,1.)).xyz*.5+.5;vec2 e=abs(q.xy-.5);float m=max(e.x,e.y),f=1.;
 if(m>.42){vec3 r=(uFar*vec4(p+n*.7,1.)).xyz*.5+.5;f=texture(uFarT,vec3(r.xy,r.z-.0006));}
 if(m<.5){float k=texture(uNearT,vec3(q.xy+vec2(-.0004,.0003),q.z-.0009))*.5+texture(uNearT,vec3(q.xy+vec2(.0005,-.0004),q.z-.0009))*.5;f=mix(k,f,smoothstep(.42,.5,m));}
 return f;}
vec3 fogit(vec3 c,vec3 p){vec3 v=p-uEye;float d=length(v);v/=d;float f=1.-exp(-d*uFog*exp(-max(p.y,0.)*.004));return mix(c,uHor+uSunCol*.10*max(dot(v,uSun),0.),f);}
vec4 tone(vec3 c){c=1.-exp(-c*uExp);return vec4(sqrt(c),1.);}
uniform float uDot;uniform vec3 uInk; // halftone cell in pixels
float dots(float t){vec2 p=mat2(.7071,.7071,-.7071,.7071)*gl_FragCoord.xy/uDot;float d=length(fract(p)-.5);float r=sqrt(clamp(t,0.,1.))*.72;return 1.-smoothstep(r-.09,r+.09,d);}
// Two flat bands with a printed edge: full light, then shade carrying dots that thicken with depth.
vec3 comic(vec3 c,float l,vec3 amb,float deep){float lit=smoothstep(.30,.36,l);float half_=dots((1.-smoothstep(.36,.75,l))*.42)*.45;vec3 shadeC=c*amb;vec3 dk=shadeC*vec3(.62,.58,.74);
 vec3 s=mix(shadeC,dk,dots(deep));vec3 b=c*(uSunCol*.62+amb);b=mix(b,mix(b,shadeC,.6),half_);return mix(s,b,lit);}
float h21(vec2 p){p=fract(p*vec2(.1031,.1130));p+=dot(p,p.yx+33.33);return fract((p.x+p.y)*p.x);}
)";
static const char* CITY_V = R"(
layout(location=0)in vec3 aP;layout(location=1)in vec4 aN;layout(location=2)in vec4 aC;layout(location=3)in vec2 aUv;layout(location=4)in vec4 aM;
uniform mat4 uVp;out vec3 vP,vN,vC;out vec2 vUv,vE;flat out ivec2 vM;
void main(){vP=aP;vN=aN.xyz;vC=aC.rgb*aC.rgb;vUv=aUv;vM=ivec2(aM.xy+.5);vE=aM.zw/255.;gl_Position=uVp*vec4(aP,1.);}
)";
static const char* CITY_F = R"(
in vec3 vP,vN,vC;in vec2 vUv,vE;flat in ivec2 vM;out vec4 o;
float bx(vec2 p,vec2 a,vec2 b,vec2 w){vec2 s=smoothstep(a-w,a+w,p)*(1.-smoothstep(b-w,b+w,p));return s.x*s.y;}
void main(){vec3 n=normalize(vN),c=vC,v=normalize(vP-uEye);float dist=length(vP-uEye);int m=vM.x;vec3 glow=vec3(0.);float spec=0.,ao=1.;vec3 refl=vec3(0.);float win0=0.;
 float grime=texture(uNoise,vP.xz*.021+vP.y*vec2(.013,.017)).r;
#ifdef WALL
 {
  vec2 id=floor(vUv),f=vUv-id,w=clamp(fwidth(vUv)*.75,.001,.5);float seed=float(vM.y);
  vec2 a,b;if(m==1){a=vec2(.05,.16);b=vec2(.95,.97);}else if(m==2){a=vec2(.22,.24);b=vec2(.78,.82);}else if(m==3){a=vec2(.30,.26);b=vec2(.70,.80);}else{a=vec2(.015,.36);b=vec2(.985,.90);}
  bool shop=id.y<.5&&m!=1;if(shop){a=vec2(.06,.10);b=vec2(.94,.70);}
  float win=bx(f,a,b,w);vec2 far=smoothstep(.22,.5,w);float avg=(b.x-a.x)*(b.y-a.y);win=mix(win,avg,max(far.x,far.y));
  float r=h21(id+seed*7.13),near=1.-smoothstep(.12,.4,max(w.x,w.y));
  float top=smoothstep(b.y-.16,b.y,f.y)*near;                       // shadow under the lintel
  vec3 frame=c*(.95+.10*step(.55,grime));if(m==3){float br=step(.5,fract(vUv.y*13.))*.06;frame*=1.-br*near;}
  if(m!=1){float sill=bx(f,vec2(a.x-.04,a.y-.05),vec2(b.x+.04,a.y),w)*near;frame=mix(frame,c*1.35+.03,sill*.8);frame*=1.-.10*step(f.y,.05)*near;}
  if(shop){float aw=bx(f,vec2(.03,.70),vec2(.97,.86),w);vec3 ac=r<.33?vec3(.36,.10,.06):r<.66?vec3(.08,.22,.20):vec3(.55,.36,.10);frame=mix(frame,ac*(.7+.5*step(.5,fract(f.x*6.))*near),aw*step(.25,h21(id+3.)));}
  vec3 rd=reflect(v,n+vec3(r-.5,h21(id+9.)-.5,0.)*.03*near);float fr=1.-max(dot(-v,n),0.);fr=.10+.75*fr*fr*fr*fr;if(m==1)fr+=.16;
  float skyline=smoothstep(-.05,.22,rd.y);vec3 rs=mix(uHor*.35,mix(uHor,uZen,min(1.,max(rd.y,0.)*1.6)),skyline);
  vec3 glass=(m==1?c*.35:vec3(.035,.045,.05))+(r>.7?vec3(.10,.09,.07)*uAmb*step(f.y,mix(.3,.9,h21(id+5.))):vec3(0.));
  glass*=1.-.6*top;
  float lit=step(1.-uLights*(shop?.95:.42),h21(id*1.7+seed));vec3 warm=mix(vec3(1.,.62,.28),vec3(.85,.92,1.),step(.82,r));
  glow=warm*lit*win*(shop?.9:.55)*(.5+.5*r)*smoothstep(0.,.3,uLights)*(.65+.35*f.y);
  float rim=bx(f,a-w*1.3,b+w*1.3,w)-bx(f,a+w*.4,b-w*.4,w);c=mix(frame,glass,win);c=mix(c,uInk,clamp(rim,0.,1.)*near*.85);win0=win*(1.-.7*top);refl=rs*(.30+.6*fr)*(.8+.35*r);spec=win;
  ao=mix(.62,1.,smoothstep(0.,22.,vP.y));
 }
#else
 if(m==5){
  const float P=84.;vec2 q=vP.xz/P;vec2 d=(fract(q+.5)-.5)*P,ad=abs(d);vec2 al=vP.zx;float fw=max(dist*.0012,.02);
  bool out_=max(abs(vP.x),abs(vP.z))>505.+11.;
  c*=.92+.16*grime;float wear=texture(uNoise,vP.xz*.11).r;c*=.9+.2*wear;
  if(!out_){float inter=step(ad.x,11.)*step(ad.y,11.);vec3 paint=vec3(.62,.60,.54);float vis=1.-smoothstep(120.,260.,dist);
   for(int i=0;i<2;i++){float a=i==0?ad.x:ad.y,b=i==0?ad.y:ad.x,l=i==0?vP.z:vP.x;if(a<8.&&inter<.5){
     float dash=smoothstep(.5-.02,.5+.02,abs(fract(l/6.)-.5)*2.);float s=(1.-smoothstep(.07,.07+fw,abs(a-3.7)))*dash;s=max(s,(1.-smoothstep(.06,.06+fw,abs(a-.16)))*1.);
     float cw=step(b,16.)*step(12.2,b)*smoothstep(.2,.3,abs(fract(a/1.3)-.5));cw*=step(a,7.6);s=max(s,cw);
     vec3 pc=a<.4&&cw<.5?vec3(.62,.40,.08):paint;c=mix(c,pc,s*vis*(.55+.45*wear));}}
   }else c=vec3(.42,.36,.29)*(.8+.3*grime);
  ao=.86;
 }else if(m==6){c*=.88+.18*step(.5,grime);}
 else if(m==9){vec2 t=abs(fract(vP.xz/2.)-.5);float g=1.-smoothstep(.0,.03,.5-max(t.x,t.y));c*=(.95+.10*step(.55,grime))*(1.-.22*g*(1.-smoothstep(30.,70.,dist)));ao=.88;}
 else if(m==7){float b=texture(uNoise,vP.xz*.35).r;c*=.86+.16*step(.5,grime)+.12*step(.62,b);ao=.95;}
 else if(m==8){glow=c*uLights*2.4;}
#endif
 float nl=max(dot(n,uSun),0.);if(m==10)nl=nl*.7+.2;float sh=nl>.001?shade(vP,n):0.;
 vec3 amb=uAmb*(.80+.30*n.y+.12*n.x);float deep=clamp((1.-ao)*1.5+.10*(1.-n.y),0.,.62);
 vec3 col=comic(c,nl>.05?(.30+nl)*sh:0.,amb,deep*smoothstep(260.,60.,dist));
#ifdef WALL
 {float band=smoothstep(.52,.54,fract((vP.x+vP.z)*.045+vP.y*.030));col=mix(col,col*.35+refl*1.5,clamp(win0*.85,0.,1.));col+=win0*band*vec3(.10,.13,.15)*(uSunCol*.2+uAmb)*step(fract((vP.x+vP.z)*.045+vP.y*.030),.80);}
#endif
 if(uLights>.01&&vP.y<14.&&m!=8){vec2 b=(fract(vP.xz/84.+.5)-.5)*84.;vec2 e=abs(abs(b)-11.);float lp=exp(-min(e.x,e.y)*.22)*exp(-vP.y*.2);col+=c*vec3(1.,.62,.30)*lp*uLights*.95;}
 col+=glow;vec2 fe=max(fwidth(vE),1e-5),ed=min(vE,1.-vE)/fe;float wd=mix(2.3,.9,smoothstep(20.,260.,dist))*uDot*.2;
 float ink=1.-smoothstep(wd-.8,wd+.4,min(ed.x,ed.y));ink*=1.-smoothstep(.10,.30,max(fe.x,fe.y));
 col=mix(col,uInk,ink*.92);o=tone(fogit(col,vP));}
)";
static const char* DEPTH_V = "layout(location=0)in vec3 aP;uniform mat4 uVp;void main(){gl_Position=uVp*vec4(aP,1.);}";
static const char* DEPTH_F = "void main(){}";
#define SKIN "layout(location=0)in vec3 aP;layout(location=1)in vec4 aN;layout(location=2)in uvec4 aJ;uniform mat4 uVp;uniform mat4 uB[16];mat4 sk(){float w=float(aJ.z)/255.;return uB[aJ.x]*w+uB[aJ.y]*(1.-w);}\n"
static const char* BODYD_V = SKIN "void main(){gl_Position=uVp*(sk()*vec4(aP,1.));}";
static const char* BODY_V = SKIN "uniform vec3 uPal[8];uniform float uGlow;out vec3 vP,vN,vC;flat out float vG;flat out int vK;void main(){mat4 m=sk();vec4 p=m*vec4(aP,1.);vP=p.xyz;vN=mat3(m)*aN.xyz;vC=uPal[aJ.w];vG=aJ.w==7u?uGlow:0.;vK=int(aJ.w);gl_Position=uVp*p;}";
static const char* BODY_F = R"(
in vec3 vP,vN,vC;flat in float vG;flat in int vK;out vec4 o;
void main(){vec3 n=normalize(vN),v=normalize(vP-uEye),c=vC;float nl=max(dot(n,uSun),0.),sh=shade(vP,n);
 vec3 amb=uAmb*(.92+.25*n.y);float ndv=max(dot(-v,n),0.);vec3 col=comic(c,nl>.02?(.12+nl)*sh:0.,amb,.16+.3*(1.-n.y)*.5);
 float sp=max(dot(reflect(v,n),uSun),0.);if(vK==3||vK==4)col+=(uSunCol*sh+uAmb*.3)*smoothstep(.90,.93,sp)*(vK==4?.55:.25);
 if(vK==4){float g=reflect(v,n).y;col+=skyc(vec3(0.,.6,.8))*smoothstep(.30,.34,g)*(1.-smoothstep(.62,.66,g))*.30;}
 col+=c*(uSunCol*.25+uAmb*.35)*smoothstep(.70,.74,1.-ndv)*step(0.,n.y)*(.35+.65*sh);
 col+=c*vec3(1.,.62,.30)*uLights*.35*exp(-vP.y*.05);col+=c*vec3(.30,.32,.42)*max(uLights-.6,0.);o=tone(fogit(col+vC*vG*3.,vP));}
)";
// Ink outline: the same body, inside out and slightly fatter.
static const char* HULL_V = SKIN "uniform vec3 uEye;uniform float uPx;void main(){mat4 m=sk();vec4 p=m*vec4(aP,1.);vec3 n=normalize(mat3(m)*aN.xyz);float d=length(p.xyz-uEye);p.xyz+=n*(uPx*(.35+min(d,40.)));gl_Position=uVp*p;}";
static const char* HULL_F = "out vec4 o;uniform vec3 uInk;void main(){o=vec4(sqrt(uInk),1.);}";
#define CARV "layout(location=0)in vec3 aP;layout(location=1)in vec4 aN;layout(location=2)in vec4 aC;layout(location=5)in vec4 iP;layout(location=6)in vec4 iC;uniform mat4 uVp;vec3 rt(vec3 p){float s=sin(iP.w),c=cos(iP.w);return vec3(p.x*c+p.z*s,p.y,-p.x*s+p.z*c);}\n"
static const char* CARD_V = CARV "void main(){vec3 p=aP;if(iC.w>.5&&p.y>1.)p.y*=1.35;gl_Position=uVp*vec4(rt(p)+iP.xyz,1.);}";
static const char* CAR_V = CARV "uniform float uLights;out vec3 vP,vN,vC;flat out float vG;flat out int vK;void main(){vec3 p=aP;if(iC.w>.5&&p.y>1.)p.y*=1.35;vP=rt(p)+iP.xyz;vN=rt(aN.xyz);vC=aC.a<.4?iC.rgb:aC.rgb;vG=aC.a>.9?uLights*1.2+.08:0.;vK=aC.a<.4?3:aC.a<.6?4:0;gl_Position=uVp*vec4(vP,1.);}";
static const char* CARH_V = CARV "uniform vec3 uEye;uniform float uPx;void main(){vec3 p=aP;if(iC.w>.5&&p.y>1.)p.y*=1.35;p=rt(p+aN.xyz*uPx*(.35+min(length(iP.xyz-uEye),60.)))+iP.xyz;gl_Position=uVp*vec4(p,1.);}";
static const char* WATER_V = "uniform mat4 uVp;uniform vec3 uEye;out vec3 vP;void main(){vec2 q=vec2(gl_VertexID&1,gl_VertexID>>1)*2.-1.;vP=vec3(q.x*3200.,-2.6,q.y*3200.);gl_Position=uVp*vec4(vP,1.);}";
static const char* WATER_F = R"(
in vec3 vP;out vec4 o;
void main(){vec3 v=vP-uEye;float d=length(v);v/=d;float t=uClock;vec2 a=texture(uNoise,vP.xz*.013+t*.012).rg-.5,b=texture(uNoise,vP.zx*.047-t*.02).rg-.5;
 float near=1.-smoothstep(80.,420.,d);float wv=a.x+b.x*.6;float st=(1.-smoothstep(.0,.035,abs(wv-.02)))*step(.02,b.y);float f=pow(1.-max(-v.y,0.),4.);
 vec3 c=mix(vec3(.05,.42,.52),vec3(.10,.58,.62),step(.05,wv)*near)*(uAmb*1.1+uSunCol*.32);c=mix(c,skyc(vec3(v.x,.12,v.z)),f*.55);c=mix(c,vec3(1.)*(uAmb+uSunCol*.3),st*near*.75);
 float gl=pow(max(dot(normalize(vec3(v.x,-v.y,v.z)),uSun),0.),24.);c+=uSunCol*step(.62,gl+wv*1.2)*.5;o=tone(fogit(c,vP));}
)";
static const char* FULL_V = "out vec2 vUv;void main(){vUv=vec2(gl_VertexID&1,gl_VertexID>>1)*2.;gl_Position=vec4(vUv*2.-1.,1.,1.);}";
static const char* SKY_F = R"(
in vec2 vUv;out vec4 o;uniform vec3 uF,uR,uU;uniform vec2 uTan;
void main(){vec2 p=vUv*2.-1.;vec3 d=normalize(uF+uR*p.x*uTan.x+uU*p.y*uTan.y);vec3 c=skyc(d);
 float s=dot(d,uSun);c=mix(c,uSunCol*.9+.3,smoothstep(.9982,.9984,s));c=mix(c,uSunCol*.45+uHor*.5,dots(smoothstep(.955,.9984,s)*.55)*step(s,.9984)*.55);
 if(d.y>.01){vec2 q=d.xz/(d.y+.16);float n=texture(uNoise,q*.040+uClock*.0006).r*.72+texture(uNoise,q*.11-uClock*.0009).g*.28;
  float e=smoothstep(.02,.16,d.y),th=.60,w=max(fwidth(n),.0015);float cl=smoothstep(th-w,th+w,n)*step(.02,d.y);vec3 lit=uAmb*.9+uSunCol*.30+uHor*.12;vec3 un=mix(uAmb*.8+uHor*.25,lit,.35);
  vec3 cc=mix(lit,un,dots(1.-smoothstep(th,th+.10,n)));c=mix(c,cc,cl*e);c=mix(c,uInk*.6+c*.4,(1.-smoothstep(w,w*2.6,abs(n-th)))*e*.55);
  if(uLights>.6){vec2 g=floor(d.xz/(d.y+.4)*160.);float st=step(.9965,h21(g));c+=vec3(.7,.8,1.)*st*(1.-cl)*(uLights-.6)*1.6;}}
 o=tone(c);}
)";
static const char* FX_V = "layout(location=0)in vec3 aP;layout(location=1)in vec4 aC;layout(location=2)in vec2 aUv;uniform mat4 uVp;out vec4 vC;out vec2 vUv;void main(){vC=aC;vUv=aUv;gl_Position=uVp*vec4(aP,1.);}";
static const char* FX_F = "in vec4 vC;in vec2 vUv;out vec4 o;void main(){float r=dot(vUv,vUv);float a=vC.a*(1.-smoothstep(.35,1.,r));o=vec4(vC.rgb,a);}";
static const char* UI_V = "layout(location=0)in vec2 aP;layout(location=1)in vec2 aUv;layout(location=2)in vec4 aC;out vec4 vC;out vec2 vUv;void main(){vC=aC;vUv=aUv;gl_Position=vec4(aP.x/960.-1.,1.-aP.y/540.,0.,1.);}";
static const char* UI_F = "in vec4 vC;in vec2 vUv;out vec4 o;uniform sampler2D uT;void main(){float a=1.;if(vUv.x>=0.){float d=texture(uT,vUv).r,w=max(fwidth(d)*.7,.004);a=smoothstep(.5-w,.5+w,d);}o=vec4(vC.rgb,vC.a*a);}";
static const char* DOWN_F = "in vec2 vUv;out vec4 o;uniform sampler2D uT;uniform vec2 uPx,uS;void main(){vec2 u=vUv*uS;vec3 c=(texture(uT,u+uPx*vec2(-1,-1)).rgb+texture(uT,u+uPx*vec2(1,-1)).rgb+texture(uT,u+uPx*vec2(-1,1)).rgb+texture(uT,u+uPx).rgb)*.25;float l=max(c.r,max(c.g,c.b));o=vec4(c*smoothstep(.80,1.,l),1.);}";
static const char* BLUR_F = "in vec2 vUv;out vec4 o;uniform sampler2D uT;uniform vec2 uPx,uS;void main(){vec2 u=vUv*uS;vec3 c=texture(uT,u).rgb*.227;c+=(texture(uT,u+uPx*1.385).rgb+texture(uT,u-uPx*1.385).rgb)*.316;c+=(texture(uT,u+uPx*3.23).rgb+texture(uT,u-uPx*3.23).rgb)*.0703;o=vec4(c,1.);}";
static const char* POST_F = R"(
in vec2 vUv;out vec4 o;uniform sampler2D uT,uB;uniform float uBlur,uDim,uSat;uniform vec2 uS;uniform vec4 uFlash;
void main(){vec2 p=vUv-.5;float r=dot(p,p);vec2 lim=uS-vec2(.0012,.002);vec3 c=texture(uT,min(vUv*uS,lim)).rgb;
 if(uBlur>.01){vec2 s=p*uBlur*r*.10;for(int i=1;i<4;i++)c+=texture(uT,min((vUv-s*float(i))*uS,lim)).rgb;c*=.25;}
 c+=texture(uB,min(vUv*uS,uS-vec2(.004,.007))).rgb*.22;float l=dot(c,vec3(.3,.59,.11));c=mix(vec3(l),c,uSat);c=mix(c,c*c*(3.-2.*c),.22);c*=1.-r*.22;
 c=mix(c,uFlash.rgb,uFlash.a*smoothstep(.05,.5,r));o=vec4(c*(1.-uDim),1.);}
)";
