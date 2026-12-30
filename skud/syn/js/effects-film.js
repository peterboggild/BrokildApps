/* Cinema: the picture graded as films of different kinds are, and three kinds of film stock. Filters only: they change colour, light,
   grain and what the lens does, and put nothing into the picture that was not there. How an entry is written stands in effects.js.
   Each takes after films that are named in its hint; none copies one. film = the functions for grain shared with the film filters. */
import { FOG, SOFT } from './effects-dark.js';

const CINE = `
float skin_(vec3 c){ float mx=max(c.r,max(c.g,c.b)),mn=min(c.r,min(c.g,c.b)),s=(mx-mn)/max(mx,.02); return smoothstep(0.,.10,c.r-c.g)*smoothstep(-.02,.10,c.g-c.b)*smoothstep(.10,.28,s)*smoothstep(.85,.55,s)*smoothstep(.12,.3,mx); }
vec3 sat_(vec3 c,float s){ return max(mix(vec3(grey(c)),c,s),0.); }
vec3 split_(vec3 c,vec3 sh,vec3 hi,float k){ return c*mix(vec3(1.),mix(sh,hi,smoothstep(.12,.72,grey(c))),k); } // one colour for the shadows, another for the lights
vec3 screen_(vec3 a,vec3 b){ return 1.-(1.-clamp(a,0.,1.))*(1.-clamp(b,0.,1.)); }
vec3 streak_(vec2 p,float from){ vec3 s=vec3(0.); for(int i=-7;i<=7;i++){ vec3 v=textureLod(src,p+vec2(float(i)*.03*unit/size.x,0.),3.5).rgb; float m=max(v.r,max(v.g,v.b)); s+=v*smoothstep(from,from+.3,m)*(1.-abs(float(i))/8.); } return s/7.; } // a wide-screen lens draws lights out sideways
vec3 film_(vec3 c,vec2 p,float g,float fine){ int fr=int(floor(time*24.+.001)); float y=grey(c); return c+grains(p*fine,fr)*g*.14*(1.1-y)*smoothstep(-.05,.2,y+.05); }
vec3 edge_(vec3 c,vec2 p,float k){ return c*(1.-k*pow(corner(p),2.2)); }
`;
const f = (name, hint, params, glsl, group = 'Cinema') => ({ kind: 'filter', group, name, kick: 'off', mips: true, params, hint, glsl });

export const films = (film) => {
  const H = film + FOG + SOFT + CINE;
  return {
    blockbuster: f('Blockbuster', 'Teal in the dark, warm on skin and fire, deep contrast: the big summer films since about 2005.',
      { split: ['Teal and orange', 0.6], punch: ['Contrast', 0.5], glow: ['Glow', 0.3], grain: ['Grain', 0.2] },
      H + `vec3 effect(vec2 uv){ vec3 c=soft(uv,.0008); float sk=skin_(c); c=curve(c,.25+.6*punch); float y=grey(c),warm=smoothstep(-.02,.12,c.r-c.b);
  vec3 cool=mix(vec3(y),c,.75)*vec3(.72,1.02,1.16)+vec3(-.006,.012,.022)*(1.-smoothstep(0.,.4,y)),hot=sat_(c,1.+.35*split)*vec3(1.10,.99,.84);
  c=mix(c,mix(cool,hot,clamp(warm*1.2+sk,0.,1.)),split); c=screen_(c,lit_(uv,.5)*vec3(1.1,.95,.8)*glow*.8*(1.+pulse)); return edge_(film_(c,uv,grain,1.),uv,.45); }`),

    action: f('Action', 'Hard, crisp and drained, with steel in the shadows: chases and war films, the camera on the shoulder.',
      { crisp: ['Crisp', 0.5], drain: ['Drained', 0.5], steel: ['Steel', 0.5], grain: ['Grain', 0.4] },
      H + `vec3 effect(vec2 uv){ vec3 c=S(uv); c+=(c-blur_(uv,.012))*crisp*.9+(c-blur_(uv,.05))*crisp*.35; c=max(c,0.); float y=grey(c);
  c=mix(c,vec3(y),.15+.55*drain); vec3 h=mix(2.*c*y,1.-2.*(1.-c)*(1.-y),step(.5,y)); c=mix(c,h,.3+.4*drain); // the silver left in the film: the picture laid over itself
  c=curve(c,.35); c=split_(c,vec3(.86,.98,1.12),vec3(1.06,1.,.92),steel); float b=.05*steel; c=max(c-b,0.)/(1.-b); return edge_(film_(c*(1.+pulse*.2),uv,grain,.8),uv,.55); }`),

    simulation: f('Sci-fi: the simulation', 'Inside the machine everything is a little green, black is deep and skin is pale. After The Matrix (1999).',
      { green: ['Green', 0.6], crush: ['Deep black', 0.5], pale: ['Pale skin', 0.5], grain: ['Grain', 0.25] },
      H + `vec3 effect(vec2 uv){ vec3 c=soft(uv,.0009); float sk=skin_(c),y=grey(c); c=mix(c,vec3(y),.25+.3*green); c=mix(c,mix(vec3(y),c,.5)*1.05,pale*sk);
  c*=mix(vec3(1.),vec3(.80,1.08,.74),green); c+=vec3(0.,.022,.006)*green*(1.-smoothstep(0.,.45,y)); c=curve(c,.3+.6*crush); float b=.07*crush; c=max(c-b,0.)/(1.-b);
  c=screen_(c,lit_(uv,.6)*vec3(.6,1.,.6)*.25*green*(1.+pulse)); return edge_(film_(c,uv,grain,1.),uv,.5); }`),

    deepspace: f('Sci-fi: deep space', 'A ship far from home: dark, cold, old soft lenses, lights that streak sideways. After Alien (1979) and 2001 (1968).',
      { cold: ['Cold', 0.6], gloom: ['Dark', 0.45], streak: ['Lens streaks', 0.5], grain: ['Grain', 0.45] },
      H + `vec3 effect(vec2 uv){ vec2 dx=vec2(.0022*unit/size.x,0.); vec3 c=S(uv)*.5+(S(uv+dx)+S(uv-dx))*.25; float y=grey(c);
  c=mix(vec3(y),c,.7-.2*cold); c*=mix(vec3(1.),vec3(.80,.98,1.14),cold); c*=1.-.5*gloom; c=curve(c,.3+.4*gloom); c+=vec3(.004,.010,.016)*cold*(1.-smoothstep(0.,.4,y));
  c=screen_(c,streak_(uv,.55)*vec3(.55,.8,1.3)*streak*1.6*(1.+pulse)); c=screen_(c,lit_(uv,.6)*.35*streak); return edge_(film_(c,uv,grain*1.3,.7),uv,.65); }`),

    contact: f('Sci-fi: first contact', 'A grey morning with something waiting in the mist: muted, soft, no deep black and no white. After Arrival (2016).',
      { mist: ['Mist', 0.5], muted: ['Muted', 0.55], cool: ['Cool', 0.5], grain: ['Grain', 0.2] },
      H + `vec3 effect(vec2 uv){ vec2 q=uv*size/unit; vec3 c=soft(uv,.0014); float y=grey(c); c=mix(c,vec3(y),.2+.5*muted); c=mix(c,c*.78+.12,.2+.3*mist);
  c*=mix(vec3(1.),vec3(.90,1.,1.06),cool); float n=fog(q*1.1+vec2(time*.02,time*.008),881); vec3 air=blur_(uv,.10)*vec3(.9,.97,1.)+vec3(.05,.06,.065);
  c=mix(c,air,mist*(.15+.45*n*smoothstep(1.2,.1,uv.y))); return edge_(film_(c*(1.+pulse*.15),uv,grain,1.),uv,.3); }`),

    technicolor: f('Technicolor', 'Three strips of film, one for each colour: red, green and blue stronger than life. Musicals and adventures, 1935 to 1955.',
      { colour: ['Colour', 0.6], dye: ['Dyes', 0.5], glow: ['Glow', 0.35], grain: ['Grain', 0.25] },
      H + `vec3 effect(vec2 uv){ vec3 c=soft(uv,.0010); float k=.25+.5*dye; vec3 t=vec3(c.r*(1.+k)-(c.g+c.b)*k*.5,c.g*(1.+k)-(c.r+c.b)*k*.5,c.b*(1.+k)-(c.r+c.g)*k*.5); c=max(mix(c,t,.8),0.);
  c=sat_(c,1.+.6*colour); c=curve(c,.35)*vec3(1.04,1.,.94); c=screen_(c,lit_(uv,.55)*glow*.6*(1.+pulse)); c=mix(c,blur_(uv,.006)*vec3(1.04,1.,.94),.10*glow); return edge_(film_(c,uv,grain,.9),uv,.3); }`),

    seventies: f('Seventies', 'Real rooms and little light: warm, brown, too dark, pushed in the laboratory. After The Godfather (1972) and Taxi Driver (1976).',
      { warm: ['Warm', 0.6], under: ['Too dark', 0.45], fade: ['Faded black', 0.4], grain: ['Grain', 0.5] },
      H + `vec3 effect(vec2 uv){ vec3 c=soft(uv,.0015); float y=grey(c); c*=1.-.35*under; c=curve(c,.2+.3*under); c=mix(vec3(grey(c)),c,.85);
  c=split_(c,vec3(1.06,.92,.74),vec3(1.10,1.,.80),warm); c+=vec3(.045,.030,.012)*fade*(1.-smoothstep(0.,.5,y)); c=mix(c,c*.86+.05,fade*.6);
  c=screen_(c,lit_(uv,.5)*vec3(1.2,.8,.45)*.35*warm*(1.+pulse)); return edge_(film_(c,uv,grain*1.5,.6),uv,.55); }`),

    western: f('Western', 'Sun, dust and sweat: burnt yellow land under a hard sky. After Sergio Leone\'s films of the 1960s.',
      { sun: ['Sun', 0.55], dust: ['Dust', 0.4], sky: ['Sky', 0.5], grain: ['Grain', 0.4] },
      H + `vec3 effect(vec2 uv){ vec2 q=uv*size/unit; vec3 c=soft(uv,.0010); float blue=smoothstep(0.,.18,c.b-c.r); c=curve(c*(1.+.25*sun),.3+.4*sun);
  vec3 land=sat_(c,.9)*vec3(1.14,.98,.70),heaven=sat_(c,1.+.5*sky)*vec3(.80,1.,1.10)*(1.-.25*sky); c=min(mix(land,heaven,blue),vec3(1.));
  float n=fog(q*1.4+vec2(time*.04,0.),886); c=mix(c,blur_(uv,.08)*vec3(1.,.82,.55)+vec3(.10,.07,.03),dust*(.10+.35*n)*smoothstep(1.,.2,uv.y)); return edge_(film_(c*(1.+pulse*.15),uv,grain*1.2,.75),uv,.4); }`),

    thriller: f('Thriller', 'Sick yellow-green light, no colour to spare, shadows that cannot be seen into. After Se7en (1995).',
      { sick: ['Sickly', 0.55], drain: ['Drained', 0.5], crush: ['Deep black', 0.5], grain: ['Grain', 0.35] },
      H + `vec3 effect(vec2 uv){ vec3 c=soft(uv,.0009); float y=grey(c); c=mix(c,vec3(y),.25+.5*drain); c*=mix(vec3(1.),vec3(1.02,1.04,.72),sick); c+=vec3(0.,.014,.004)*sick*(1.-smoothstep(0.,.5,y));
  c=curve(c,.35+.5*crush); float b=.09*crush; c=max(c-b,0.)/(1.-b)*.92; c=screen_(c,lit_(uv,.6)*vec3(1.,.95,.6)*.2*sick*(1.+pulse)); return edge_(film_(c,uv,grain,1.),uv,.65); }`),

    noir: f('Film noir', 'Black and white with one hard lamp: deep shadows, glowing faces, a wet street. Crime films of the 1940s.',
      { hard: ['Hard light', 0.5], deep: ['Deep black', 0.5], glow: ['Glow', 0.4], grain: ['Grain', 0.4] },
      H + `vec3 effect(vec2 uv){ float y=dot(soft(uv,.0012),vec3(.30,.50,.20)),w=grey(blur_(uv,.06)); y+=(y-w)*hard*.7; float k=mix(.60,.30,hard); y=smoothstep(.46-k,.46+k,y); y*=1.-.3*deep; y=mix(y,y*y*(3.-2.*y),.5*deep);
  y=1.-(1.-y)*(1.-clamp(grey(lit_(uv,.5))*glow*.8*(1.+pulse),0.,.9)); return edge_(film_(vec3(y)*vec3(1.015,1.,.97),uv,grain*1.2,.8),uv,.6); }`),

    pastel: f('Pastel', 'Pink, yellow and powder blue, flat and tidy as a postcard. After The Grand Budapest Hotel (2014).',
      { pastel: ['Pastel', 0.6], pink: ['Pink to yellow', 0.4], even: ['Flat', 0.5], grain: ['Grain', 0.15] },
      H + `vec3 effect(vec2 uv){ vec3 c=soft(uv,.0010); c=mix(c,c*.70+.22,even); c=sat_(c,1.+.35*pastel); c=mix(c,vec3(1.),.16*pastel); c=min(c*mix(vec3(1.07,.95,.99),vec3(1.07,1.03,.86),pink),vec3(1.));
  return edge_(film_(c*(1.+pulse*.1),uv,grain*.6,1.2),uv,.15); }`),

    hongkong: f('Hong Kong night', 'Night under tubes of green and red light, pushed film, colours that run. After Chungking Express (1994).',
      { tubes: ['Tube light', 0.55], red: ['Red', 0.5], halo: ['Halo', 0.45], grain: ['Grain', 0.5] },
      H + `vec3 effect(vec2 uv){ vec3 c=soft(uv,.0016); float y=grey(c),warm=smoothstep(0.,.2,c.r-max(c.g,c.b)); c=curve(c,.45); c=sat_(c,1.+.5*red);
  vec3 tube=c*vec3(.86,1.08,.78)+vec3(0.,.02,.008)*(1.-smoothstep(0.,.45,y)); c=mix(c,tube,tubes*(1.-warm)); c=mix(c,c*vec3(1.18,.80,.84),red*warm);
  vec3 g=lit_(uv,.45); c=screen_(c,(g*.6+vec3(grey(g))*vec3(1.2,.35,.25)*.7)*halo*1.4*(1.+pulse)); return edge_(film_(c,uv,grain*1.6,.6),uv,.5); }`),

    dayfornight: f('Day for night', 'Filmed in the sun and printed as night: blue, dark, the sky held back. The old way to make a night.',
      { night: ['Night', 0.6], blue: ['Blue', 0.6], moon: ['Moonlight', 0.35], grain: ['Grain', 0.3] },
      H + `vec3 effect(vec2 uv){ vec3 c=soft(uv,.0011); float y=grey(c),up=clamp(smoothstep(.02,.2,c.b-max(c.r,c.g))+smoothstep(.75,1.,y)*.5,0.,1.); c*=(1.-.6*night)*(1.-.45*night*up);
  c=mix(c,vec3(grey(c)),.35+.35*blue); c*=mix(vec3(1.),vec3(.62,.86,1.22),blue); c=curve(c,.3); c+=vec3(.55,.7,1.)*moon*.5*pow(max(y-.35,0.),1.5)*(1.+pulse); return edge_(film_(c,uv,grain,.9),uv,.6); }`),

    // ---------------------------------------------------------------- kinds of film
    slide: f('Slide film', 'Film for projecting: rich reds, deep blue skies, dense black, hard contrast. As Kodachrome was.',
      { rich: ['Rich colour', 0.55], snap: ['Contrast', 0.5], warmth: ['Warm', 0.4], grain: ['Grain', 0.2] },
      H + `vec3 effect(vec2 uv){ vec3 c=soft(uv,.0008); c=curve(c,.25+.55*snap); c=sat_(c,1.+.45*rich); c.r*=1.+.06*rich; c.b=mix(c.b,pow(max(c.b,0.),1.12),rich); c*=mix(vec3(1.),vec3(1.05,1.,.93),warmth);
  float b=.025*snap; c=max(c-b,0.)/(1.-b); return edge_(film_(c*(1.+pulse*.15),uv,grain*.8,1.1),uv,.3); }`, 'Film stock'),

    portrait: f('Colour negative', 'Film for prints of people: soft, kind to skin, light that never burns out. As portrait film is.',
      { gentle: ['Soft', 0.55], skinw: ['Warm skin', 0.5], airy: ['Air', 0.4], grain: ['Grain', 0.3] },
      H + `vec3 effect(vec2 uv){ vec3 c=soft(uv,.0011); float sk=skin_(c),y=grey(c); c=mix(c,c*.86+.07,gentle); c=mix(c,c/(c+.25)*1.25,.5*gentle); c=sat_(c,.95); c=mix(c,c*vec3(1.06,1.,.93),sk*skinw);
  c+=vec3(-.004,.006,.004)*airy*(1.-smoothstep(0.,.4,y)); c=mix(c,vec3(1.),.05*airy); return edge_(film_(c*(1.+pulse*.1),uv,grain,.9),uv,.2); }`, 'Film stock'),

    tungsten: f('Night film', 'Film made for lamps, used in the street at night: cold, with a red glow round every light. As cinema film sold for photographers is.',
      { halation: ['Red glow', 0.55], tung: ['Cold', 0.5], pushed: ['Pushed', 0.4], grain: ['Grain', 0.45] },
      H + `vec3 effect(vec2 uv){ vec3 c=soft(uv,.0012); c*=mix(vec3(1.),vec3(.86,.98,1.14),tung); c=curve(c*(1.+.2*pushed),.3+.4*pushed);
  vec3 g=lit_(uv,.5); c=screen_(c,vec3(grey(g))*vec3(1.3,.28,.16)*halation*1.3*(1.+pulse)); return edge_(film_(c,uv,grain*(1.+pushed),.7),uv,.45); }`, 'Film stock')
  };
};
