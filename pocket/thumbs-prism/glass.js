// SPDX-License-Identifier: MPL-2.0
// PRISM's face material. Geometry and hit-testing stay shared with THUMBS 3D.
// Hidden faces are opaque; spectral offsets decorate a strike, never imply a second tile.
export { VERTEX, LAYER, ROUNDED } from "./geometry.js";
export const FRAGMENT = `
uniform float layer, bending, kick, slip, t;
uniform vec3 hot;
uniform sampler2D marks;
varying vec2 at; varying vec4 vLook, vTint; varying vec2 vMore; varying float front;
float box(vec2 p, vec2 b, float r) { vec2 q=abs(p)-b+r; return length(max(q,0.0))+min(max(q.x,q.y),0.0)-r; }
float rim(vec2 p,float width,float aa) { return 1.0-smoothstep(width,width+aa,abs(box(p,vec2(.451),.07))); }
float mark(vec2 p) {
 vec2 q=p/.57+.5;
 if(q.x<0.0||q.y<0.0||q.x>1.0||q.y>1.0)return 0.0;
 float k=floor(vLook.x+.5);
 return texture2D(marks,(vec2(mod(k,3.0),floor(k/3.0))+q)/3.0).r;
}
void main(){
 if(layer<.5||front<=0.0)discard;
 float hit=vLook.y, lamp=vLook.z*vTint.a, head=vLook.w;
 float aa=max(fwidth(at.x),fwidth(at.y))*1.2;
 vec3 tint=vTint.rgb;
 if(layer<1.5){gl_FragColor=vec4(vec3(.016,.029,.035)+hot*kick*.018,1.0);return;}
 float d=box(at,vec2(.451),.07), inside=1.0-smoothstep(-aa,0.0,d);
 float live=step(.01,hit), gain=mix(.24,1.0,vTint.a), dim=mix(1.0,.38,bending);
 if(layer<2.5){
  float facing=.48+.52*clamp(front,0.0,1.0);
  vec3 base=mix(vec3(.032,.050,.060),tint*.24,live*gain)*facing;
  float dotField=1.0-smoothstep(.04,.04+aa*14.0,length(fract((at+.5)*14.0)-.5));
  base+=tint*dotField*(.035+.15*live)*gain;
  float contour=1.0-smoothstep(.014,.014+aa,abs(length(at*vec2(1.0,.8))-(.27+.05*hit)));
  base+=contour*tint*.075*live;
  float edge=rim(at,.006+.006*live,aa);
  base+=edge*mix(vec3(.10,.18,.21),tint*.7,live*gain);
  float sign=mark(at);
  base+=sign*mix(tint*.16,mix(tint,vec3(.92,1.0,.96),.55)*(.55+.4*hit),live)*gain;
  vec2 sep=vec2(.004+.012*lamp,0.0);
  vec3 spectral=vec3(rim(at-sep,.005,aa),rim(at,.005,aa),rim(at+sep,.005,aa));
  base+=spectral*lamp*.6;
  base*=dim;
  float scan=1.0-smoothstep(.018,.018+aa,abs(at.y-.36));
  base+=head*(edge*.4+scan*.85)*hot;
  base+=lamp*(tint*.4+vec3(.20,.24,.20));
  base+=vMore.y*edge*hot*.22;
  gl_FragColor=vec4(base,inside);return;
 }
 if(layer<3.5){
  float b=vMore.x, tall=max(.008,abs(b)*.37), center=b>0.0?-tall:tall;
  float bar=1.0-smoothstep(0.0,aa,max(abs(at.x)-.29,abs(at.y-center)-tall));
  float stripe=.7+.3*step(.5,fract((at.y+.5)*24.0));
  vec3 col=b>0.0?vec3(.78,.96,.46):vec3(.63,.48,.96);
  gl_FragColor=vec4(col,bar*stripe*bending*(abs(b)>.001?.85:.3));return;
 }
 float glow=pow(max(0.0,1.0-length(at)),3.0);
 gl_FragColor=vec4(tint*lamp*.38*glow,1.0);
}`;
