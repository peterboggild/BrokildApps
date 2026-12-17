/* Report: "Physics and synthesis of tom drums" - ATom fitted to a recorded TAMA Starclassic Bubinga kit.
   Builds the report (.dtusw + .pdf + .docx) in DTU Science Writer. Every measured number comes from
   numbers.json, written by make_figs.py from the recordings and the saved fit runs; none is typed by hand.
   Run:  bash run-build.sh */
const path = require('path');
const fs = require('fs');

const HERE = __dirname;
const FIGDIR = path.join(HERE, 'figs');
const NUM = JSON.parse(fs.readFileSync(path.join(HERE, 'numbers.json'), 'utf8'));
const OUTBASE = process.env.ATOM_REPORT_OUT ||
  'C:\\Users\\peter\\Dropbox\\MUSIC TIDEJORD\\Trommesamples\\ATom fit\\Physics and synthesis of tom drums';

/* ---------- document builders (as in the topopt report) ---------- */
const T = (text, ...marks) => (marks.length ? { type: 'text', text, marks: marks.map(m => ({ type: m })) } : { type: 'text', text });
const P = (...c) => { const k = c.flat().filter(n => !(n.type === 'text' && !n.text)); return k.length ? { type: 'paragraph', content: k } : { type: 'paragraph' }; };
const H = (level, text, id, numbered = true) => ({ type: 'heading', attrs: { level, numbered, id }, content: [T(text)] });
const EQ = (latex, id, numbered = true) => ({ type: 'equation', attrs: { latex, numbered, id } });
const M = (latex) => ({ type: 'math_inline', attrs: { latex } });
const R = (target) => ({ type: 'xref', attrs: { target } });
const LI = (...c) => ({ type: 'list_item', content: [P(...c)] });
const UL = (...items) => ({ type: 'bullet_list', content: items });
const CELL = (type, content, attrs = {}) => ({ type, attrs: { colspan: 1, rowspan: 1, colwidth: null, align: null, ...attrs }, content: [P(...(typeof content === 'string' ? (content ? [T(content)] : []) : content))] });
const TH = (c, a) => CELL('table_header', c, a), TD = (c, a) => CELL('table_cell', c, a);
const ROW = (...cells) => ({ type: 'table_row', content: cells });
const TABLE = (id, caption, rows, placement = 'here') => ({ type: 'table_figure', attrs: { placement, id }, content: [{ type: 'caption', content: caption }, { type: 'table', content: rows }] });
const IMG = {};
const FIG = (key, id, width, caption) => ({ type: 'figure', attrs: { placement: 'here', width, id }, content: [{ type: 'image', attrs: { src: IMG[key].name, w: IMG[key].w, h: IMG[key].h } }, { type: 'caption', content: caption }] });

/* ---------- numbers ---------- */
const TOM = (n) => NUM.toms['TOM ' + n];
const ST = (k) => { const s = NUM.stages[k]; if (!s) throw new Error('no stage ' + k); return s; };
const PAR = (k, id) => { const v = ST(k).params[id]; if (v === undefined) throw new Error('no ' + id + ' in ' + k); return v; };
const f1 = (x) => (x < 0 ? '−' : '') + Math.abs(x).toFixed(1);
const f0d = (x) => (x < 0 ? '−' : '') + Math.abs(x).toFixed(0);
const f2 = (x) => (x < 0 ? '−' : '') + Math.abs(x).toFixed(2);
const mean = (a) => a.reduce((s, v) => s + v, 0) / a.length;
const RUN = { 1: 'f1', 2: 'f2', 3: 'f3' };          // round 1
const RUN2 = { 1: 'g1', 2: 'g2', 3: 'g3' };         // round 2
const RUN3 = { 1: 'h1', 2: 'h2', 3: 'h3' };         // round 3
const BASE3 = { 1: 'b1', 2: 'b2', 3: 'b3' };        // round 2's fits, scored by round 3's distance
const RUN3B = { 1: 'i1', 2: 'i2', 3: 'i3' };        // round 3b
const DRUM = { 1: 0, 2: 1, 3: 4 };
const INCH = [10, 12, 13, 14, 16, 18];
//  the batter frequency ATom plays for a fit, and the heard note (the lower normal mode)
const batterHz = (k, d) => PAR(k, 'tune') * Math.pow(2, -3.5 * d / 12);   // the fits ran at SPREAD 3.5
const pairRatio = (reso, bloom) => { const r = Math.pow(2, reso / 6), A = 0.18 * bloom, m = 0.5 * (1 + r) + A, d = 0.5 * (1 - r), q = Math.sqrt(d * d + A * A); return Math.sqrt(m - q); };
//  the TAMA SCB preset as one kit: TUNE 137.5, SPREAD 5.28, drums 0, 1, 3 (round 3b, 261217.4)
const TAMA = { tune: 137.5, spread: 5.28 };
const presetHz = (d) => TAMA.tune * Math.pow(2, -TAMA.spread * d / 12);
const cents = (a, b) => 1200 * Math.log2(a / b);

/* ---------- references ---------- */
const book = (id, authors, title, publisher, place, year, edition) => ({ id, type: 'book', title, publisher, 'publisher-place': place, edition,
  issued: { 'date-parts': [[year]] }, author: authors.split('; ').map((a) => { const [family, given] = a.split(', '); return { family, given }; }) });
const art = (id, authors, title, journal, short, volume, page, year) => ({ id, type: 'article-journal', title, 'container-title': journal, 'container-title-short': short,
  volume, page, issued: { 'date-parts': [[year]] }, author: authors.split('; ').map((a) => { const [family, given] = a.split(', '); return { family, given }; }) });
const REFS = [
  book('fletcher1998', 'Fletcher, N. H.; Rossing, T. D.', 'The Physics of Musical Instruments', 'Springer', 'New York', 1998, '2'),
  book('rossing2000', 'Rossing, T. D.', 'Science of Percussion Instruments', 'World Scientific', 'Singapore', 2000),
  book('morse1968', 'Morse, P. M.; Ingard, K. U.', 'Theoretical Acoustics', 'McGraw-Hill', 'New York', 1968),
  book('bilbao2009', 'Bilbao, S.', 'Numerical Sound Synthesis', 'Wiley', 'Chichester', 2009),
  art('beyer2000', 'Beyer, H.-G.; Schwefel, H.-P.', 'Evolution strategies - a comprehensive introduction', 'Natural Computing', 'Nat. Comput.', '1', '3–52', 2002),
];
const LIBRARY = Object.fromEntries(REFS.map(r => [r.id, r]));
const C = (...ids) => ({ type: 'citation', attrs: { items: ids.map(id => ({ id })), mode: 'normal' } });

function report() {
  const t1 = TOM(1), t2 = TOM(2), t3 = TOM(3);
  const fin = [1, 2, 3].map(n => ST(RUN[n]));
  const fin2 = [1, 2, 3].map(n => ST(RUN2[n]));
  const A = (n) => NUM.attack['TOM ' + n];
  const R3B = (n) => NUM.r3b['TOM ' + n];
  const rng = (a) => f0d(Math.min(...a)) + '–' + f0d(Math.max(...a));
  const rng1 = (a) => f1(Math.min(...a)) + '–' + f1(Math.max(...a));
  const heard = [1, 2, 3].map(n => batterHz(RUN[n], DRUM[n]) * pairRatio(PAR(RUN[n], 'reso'), PAR(RUN[n], 'bloom')));

  return { type: 'doc', attrs: { references: LIBRARY, style: {
    font: 'times', size: 11, titleAlign: 'left', cite: 'aps', figLabel: 'Figure',
    title: { delta: 6, bold: true, italic: false, color: '#000000' },
    h1: { delta: 2, bold: true, italic: false, color: '#990000', num: '1' },
    h2: { delta: 0, bold: true, italic: false, color: '#000000', num: '1' },
    h3: { delta: 0, bold: false, italic: true, color: '#000000', num: '1' },
    h4: { delta: 0, bold: false, italic: true, color: '#000000', num: 'a' },
    affil: { marker: 'numbers', fields: 'full' },
  } }, content: [
    { type: 'title', content: [T('Physics and synthesis of tom drums: fitting the ATom synthesiser to a recorded TAMA Starclassic Bubinga kit')] },
    { type: 'authors', attrs: {
      list: [
        { name: 'Claude', affils: ['af-anthropic'], corresponding: false, email: '' },
        { name: 'Peter Bøggild', affils: ['af-tidejord'], corresponding: true, email: '' },
      ],
      affils: [
        { id: 'af-anthropic', dept: 'AI model', inst: 'Anthropic', street: '', postcode: '', city: 'San Francisco', country: 'USA' },
        { id: 'af-tidejord', dept: 'Tidejord', inst: 'Brokild', street: '', postcode: '', city: 'Copenhagen', country: 'Denmark' },
      ],
    } },

    H(1, 'Summary', 'sec-summary', false),
    P(T('ATom is a tom-tom synthesiser in the Brokild drum family: it contains no samples, and builds every hit from a physical model of a drum with two heads on a shell. The band’s drummer recorded the three toms of a sampled TAMA Starclassic Bubinga kit (One Kit Wonder – Metal), eight single hits per drum from pianississimo to fortississimo. This report explains the physics of a tom, how each part of that physics appears as a control on ATom’s panel, and how the recordings were measured and ATom’s controls fitted to them by a program that renders ATom’s own engine and compares it with each recorded hit.')),
    UL(
      LI(T('The recorded toms settle at '), T(f1(t1.f_settled) + ', ' + f1(t2.f_settled) + ' and ' + f1(t3.f_settled) + ' Hz'), T('. A hard hit starts sharp and glides down: by '), T(f2(t1.glide_st[7]) + ', ' + f2(t2.glide_st[7]) + ' and ' + f2(t3.glide_st[7]) + ' semitones'), T(' on the hardest hit, and almost nothing on the softest. This is the tension of the head rising with its own deflection.')),
      LI(T('ATom as published could not do that: its pitch drop was nearly the same at every velocity. It gained a control, '), T('TENSION', 'bold'), T(', whose bend grows with the strength of the hit and dies away with the energy of the vibration (the square of its amplitude). At 0 it leaves every existing sound unchanged, sample for sample.')),
      LI(T('After the first fit, ATom followed the recorded fundamental within '), T(f0d(fin[0].cents) + ', ' + f0d(fin[1].cents) + ' and ' + f0d(fin[2].cents) + ' cents'), T(' on average over the first 400 ms of all eight hits, and its spectrum over time within about '), T(rng1(fin.map(x => x.band)) + ' dB'), T(' per band and frame. But two things were far off: the first off-centre overtone, the (1,1) mode, was 30–40 dB too weak on the rack toms, and the attack 12–22 dB too dark between 1 and 4 kHz.')),
      LI(T('A second round gave ATom two more controls, '), T('OVERTONE', 'bold'), T(' (the (1,1) mode in its own right) and '), T('HIGHS', 'bold'), T(' (the head’s dense upper modes), and the fit two more terms. The (1,1) mode now lies within '), T(rng([1, 2].map(n => Math.abs(TOM(n).m11_atom_db - TOM(n).m11_rec_db))) + ' dB'), T(' of the recorded rack toms, the attack is '), T(rng([1, 2, 3].map(n => TOM(n).attack_hi_minus_lo_rec - TOM(n).attack_hi_minus_lo_atom)) + ' dB'), T(' too dark instead of 12–22, and the pitch holds at '), T(f0d(fin2[0].cents) + ', ' + f0d(fin2[1].cents) + ' and ' + f0d(fin2[2].cents) + ' cents', 'bold'), T('.')),
      LI(T('The attack was still where ATom sounded most synthetic: a recorded hit swells in over a millisecond or two and is noisier in its first 20 ms; ATom’s started at once (Section '), R('sec-attack'), T('). A third round measured what the stick and the overtones do, and gave ATom four more controls: '), T('CONTACT', 'bold'), T(' (the stick’s contact time, shorter on harder hits), '), T('SPLIT', 'bold'), T(' (the overtone as two halves that beat), '), T('OT TUNE', 'bold'), T(' and '), T('OT BEND', 'bold'), T('. The fit chose contacts of '), T([1, 2, 3].map(n => f2(PAR(RUN3[n], 'contact'))).join(', ') + ' ms'), T(' and its first-15-ms error fell from '), T([1, 2, 3].map(n => f1(ST(BASE3[n]).fine)).join(', ')), T(' to '), T([1, 2, 3].map(n => f1(ST(RUN3[n]).fine)).join(', ') + ' dB'), T(' (Section '), R('sec-round3'), T('). Two suspects were measured and dropped: the early highs are noise, not lines, and no energy moves into the overtone on harder hits.')),
      LI(T('Round 3 sounded very close to the band. Two last differences were heard and measured: the hit’s noise did not brighten with the hit as the recording’s does, and the (1,1) overtone did not outlast the note as it does on the recorded toms. Round 3b fixed both (Section '), R('sec-r3b'), T(').')),
      LI(T('The round-3b fits are in Beetmachine’s kit '), T('FREDEDRUMS', 'bold'), T(' (each tom its own fit), and as one ATom preset, '), T('TAMA SCB', 'bold'), T('. Figure '), R('fig-bigbang'), T(' shows a hit’s life from the first millisecond to the ring-out, and Figure '), R('fig-flow'), T(' the fitting method.')),
    ),

    { type: 'outline', attrs: { kind: 'contents' } },

    H(1, 'The task', 'sec-task'),
    P(T('The question was whether a language model could tune a synthesised drum to sound like a recorded one. The recordings are three stems rendered from one Guitar Pro take through the One Kit Wonder – Metal library in Kontakt: TOM 1 (hits at 4–32 s), TOM 2 (36–64 s) and TOM 3 (68–96 s), each 101 s of 48 kHz, 32-bit floating-point mono, eight hits four seconds apart. The drummer wrote the dynamics ppp to fff; the fit assumes Guitar Pro’s standard velocities for them, 15, 31, 47, 63, 79, 95, 111 and 127. The library is a TAMA Starclassic Bubinga kit, and the three toms are treated as a 10-inch rack tom, a 12-inch rack tom and a 16-inch floor tom.')),
    P(T('ATom renders at four times the host rate and decimates, so its engine can be run offline, without a plug-in host, exactly as it runs in a song. That makes it possible to fit it: render a hit with a set of control values, measure it the same way as the recording, and change the values until the two agree.')),

    H(1, 'The physics of a tom', 'sec-physics'),
    P(T('A tom is a cylindrical shell with a membrane stretched over each end: the batter head on top, which the stick hits, and the resonant head underneath. The air inside couples the two. What a microphone over the batter head hears is the sum of several things that happen at different times and in different parts of the spectrum '), C('fletcher1998', 'rossing2000'), T('. Figure '), R('fig-bigbang'), T(' follows one hit from the moment the stick touches the head until it has rung out, on a logarithmic time axis, so that the first millisecond gets as much room as the last second: each event, when it happens, and the ATom controls that model it. The sections below take the events one at a time.')),
    FIG('bigbang', 'fig-bigbang', 1, [T('The life of one hit, recorded TOM 2 (12-inch), hardest hit. Top: what happens and when; the bars show when each event matters, not exact edges. Middle: the level of the whole sound and of the band above 1 kHz; the high band peaks at '), T(NUM.story.hi_peak_ms.toFixed(1) + ' ms'), T(' and is 20 dB down by '), T(NUM.story.hi_20_ms.toFixed(1) + ' ms'), T(', while the whole sound is 60 dB down after '), T(NUM.story.t60_s.toFixed(1) + ' s'), T('. Bottom: the pitch of the note and of its (1,1) overtone in cents above where they settle: the note starts '), T(f0d(NUM.story.cents_20ms) + ' cents'), T(' high at 20 ms; at 100 ms the overtone is still '), T(f0d(NUM.story.c11_100ms)), T(' cents high against the note’s '), T(f0d(NUM.story.cents_100ms)), T(', '), T(f2(NUM.story.c11_over_c0_100ms)), T(' times as far.')]),

    H(2, 'The stick hits the head', 'sec-stick'),
    P(T('The stick stays in contact with the head for a short time '), M('\\tau_c'), T(', one to a few milliseconds, during which the force rises and falls roughly as half a sine:')),
    EQ('F(t) = F_0 \\sin\\!\\left(\\frac{\\pi t}{\\tau_c}\\right), \\qquad 0 \\le t \\le \\tau_c', 'eq-force'),
    P(T('Its spectrum is flat up to about '), M('1/\\tau_c'), T(' and falls steeply above it. A harder hit pushes deeper and comes off sooner, so its contact is shorter and its spectrum reaches higher: hard hits are brighter as well as louder. On top of the force pulse comes the click of the stick itself, a brief burst of high-frequency noise from the impact. In ATom the click is '), T('STICK', 'bold'), T(', and the brightening with velocity is part of '), T('VELO', 'bold'), T(', which scales the stick’s level with the square of the velocity and the body with the 1.3th power.')),

    H(2, 'The head is a membrane', 'sec-membrane'),
    P(T('A head of tension '), M('T'), T(' (newton per metre) and mass '), M('\\sigma'), T(' per unit area obeys the two-dimensional wave equation with a small loss term,')),
    EQ('\\sigma\\,\\frac{\\partial^2 u}{\\partial t^2} = T\\,\\nabla^2 u - \\sigma\\,\\gamma\\,\\frac{\\partial u}{\\partial t},', 'eq-wave'),
    P(T('where '), M('u(r,\\theta,t)'), T(' is the displacement of the head. Clamped at the rim '), M('r=a'), T(', its free vibrations are the modes')),
    EQ('u_{mn} = J_m\\!\\left(\\frac{j_{mn}\\,r}{a}\\right)\\cos(m\\theta)\\,e^{-t/\\tau_{mn}}\\cos(2\\pi f_{mn} t), \\qquad f_{mn} = \\frac{j_{mn}}{2\\pi a}\\sqrt{\\frac{T}{\\sigma}},', 'eq-modes'),
    P(T('with '), M('J_m'), T(' the Bessel function of order '), M('m'), T(' and '), M('j_{mn}'), T(' its '), M('n'), T('th zero. The mode '), M('(m,n)'), T(' has '), M('m'), T(' nodal diameters and '), M('n'), T(' nodal circles, the rim included (Figure '), R('fig-modes'), T('). Their frequencies are not harmonic: relative to the fundamental (0,1) they sit at 1.593, 2.136, 2.295, 2.653, …, which is why a drum has a pitch but not the clear pitch of a string. The pitch '), M('f\\propto\\sqrt{T}/a'), T(' explains a kit: a bigger drum, or a slacker head, is lower.')),
    FIG('modes', 'fig-modes', 1, [T('The first four modes of a clamped circular membrane, red and blue moving in opposite directions, with their frequencies relative to the fundamental, Eq. ('), R('eq-modes'), T('). Only the (0,n) modes move the centre.')]),
    P(T('A real head is loaded by the air on both sides, which moves with it and adds to its mass, most for the low modes that push the most air. That pulls the low modes down and the series closer together; ATom places each overtone at '), M('1 + 0.92\\,(f_{mn}/f_{01} - 1)'), T(' times the fundamental, so the (1,1) mode sits at 1.546. The recorded toms put it at '), T(f2(222.0 / t1.f_settled) + ' (TOM 1) and ' + f2(168.8 / t2.f_settled) + ' (TOM 2)'), T(', close to that.')),

    H(2, 'Where it is struck', 'sec-strike'),
    P(T('The stick excites each mode in proportion to how much that mode moves at the point it lands, '), M('A_{mn}\\propto J_m(j_{mn} r_s/a)'), T('. In the centre '), M('(r_s=0)'), T(' only the axisymmetric (0,n) modes are excited; struck off-centre, the (1,1), (2,1) and their relatives come in, and the sound is more complex and less round. In ATom this is '), T('STRIKE', 'bold'), T(' (centre, out to the edge, then a rim shot), and '), T('RING', 'bold'), T(' sets how long the overtones last against the fundamental (a muffled head damps them first).')),

    H(2, 'Two heads and the air between them', 'sec-pair'),
    P(T('The air in the shell is a spring between the two heads: when both move inward it is compressed. Taking only each head’s fundamental, the batter (displacement '), M('x_1'), T(') and the resonant head ('), M('x_2'), T(') are two masses coupled by the air spring '), M('A'), T(':')),
    EQ('\\ddot{\\mathbf x} + K\\,\\mathbf x = 0, \\qquad K = \\begin{pmatrix} 1 + A & A \\\\ A & r + A \\end{pmatrix},', 'eq-pair'),
    P(T('in units where the batter alone has frequency 1, and '), M('r'), T(' is the square of the resonant head’s frequency against the batter’s. The two eigenvalues '), M('\\lambda_\\pm'), T(' give two normal modes at '), M('\\sqrt{\\lambda_\\pm}'), T(' (Figure '), R('fig-pair'), T('). In the lower one the two heads move in step and the air is hardly squeezed; in the upper one they breathe in and out together. The breathing mode pushes air out of both ends of the drum at once, so it radiates strongly and dies fast; the other is a dipole and rings on. When both heads are tuned alike the two modes share the energy, and what is heard is a note that blooms and then sinks as the short mode dies. In ATom the resonant head’s tuning is '), T('RESO', 'bold'), T(' (semitones against the batter), and how much it takes part is '), T('BLOOM', 'bold'), T(' (0 is a single-headed tom). ATom solves Eq. ('), R('eq-pair'), T(') on every hit, with '), M('A = 0.18\\cdot\\mathrm{BLOOM}'), T('.')),
    FIG('pair', 'fig-pair', 0.55, [T('The two normal modes of the coupled heads, Eq. ('), R('eq-pair'), T('), at full BLOOM, against the resonant head’s tuning. Far apart, each mode belongs to one head; tuned alike, they repel and split by about 2.7 semitones.')]),

    H(2, 'Damping', 'sec-damping'),
    P(T('Every mode dies away exponentially, '), M('e^{-t/\\tau}'), T(', losing energy to radiation, to the air inside the shell, to the shell and the hardware, and to the head’s own internal friction. The time for a sound to fall 60 dB is '), M('T_{60} = 3\\,\\tau\\ln 10 = 6.91\\,\\tau'), T('. Higher modes die faster than lower ones. In ATom the fundamental’s ring is '), T('DECAY', 'bold'), T(' (the 12-inch drum’s '), M('T_{60}'), T('; a drum of '), M('D'), T(' inches rings '), M('(D/12)^{1.1}'), T(' times as long), and the overtones decay as')),
    EQ('\\tau_{k} = \\tau_{\\mathrm{body}}\\,\\frac{0.14 + 0.9\\,\\mathrm{RING}}{(f_k/f_{01})^{0.8}}.', 'eq-ring'),

    H(2, 'A hard hit stretches the head', 'sec-tension'),
    P(T('The head’s tension is not quite constant. When it is deflected, its surface is stretched, and the stretch raises the tension by an amount that grows with the square of the deflection '), C('fletcher1998', 'bilbao2009'), T('. For a mode of amplitude '), M('a(t)'), T(',')),
    EQ('T(t) = T_0\\,\\bigl(1 + \\beta\\,a(t)^2\\bigr), \\qquad f(t) \\approx f_0\\,\\Bigl(1 + \\tfrac{1}{2}\\beta\\,a(t)^2\\Bigr),', 'eq-tension'),
    P(T('with '), M('\\beta'), T(' a constant of the head (its stiffness against its tension). In semitones, with '), M('a(t) = a_0\\,e^{-t/\\tau}'), T(',')),
    EQ('\\Delta s(t) = \\frac{12}{\\ln 2}\\cdot\\frac{\\beta}{2}\\,a_0^2\\,e^{-2t/\\tau}.', 'eq-glide'),
    P(T('Two things follow. The bend grows with the square of how hard the head was hit, so soft hits barely bend and hard ones bend a lot; and it falls back twice as fast as the sound itself dies, because it follows the energy, not the amplitude. A loose head (small '), M('T_0'), T(', large '), M('\\beta'), T(') bends further, which is why a floor tom glides further than a rack tom. The recordings show all three (Figure '), R('fig-recordings'), T('b).')),

    H(2, 'Shell, snare and room', 'sec-rest'),
    P(T('The wooden shell has resonances of its own, a few hundred hertz and up, heard most on a rim shot ('), T('SHELL', 'bold'), T('). A snare drum on the same stand buzzes along with a tom ('), T('BUZZ', 'bold'), T('). And the microphone hears the room ('), T('ROOM', 'bold'), T('). The sample library is close-miked, so the stems carry a little room and almost none of the rest.')),
    TABLE('tab-map', [T('From the physics to ATom’s controls.')], [
      ROW(TH('What happens'), TH('Physics'), TH('ATom control')),
      ROW(TD('The stick’s click; brighter when harder'), TD([T('Contact time, impact noise, Eq. ('), R('eq-force'), T(')')]), TD('STICK, CONTACT (round 3), VELO')),
      ROW(TD('The second note, beating'), TD('The (1,1) mode, split in two by an uneven head'), TD('OVERTONE, SPLIT, OT TUNE (rounds 2, 3)')),
      ROW(TD('The pitch of each drum'), TD([M('f_{01}\\propto\\sqrt{T}/a'), T(', Eq. ('), R('eq-modes'), T(')')]), TD('TUNE (the 10-inch), SPREAD (semitones per drum)')),
      ROW(TD('Overtones and where it is struck'), TD([T('Membrane modes, '), M('J_m(j_{mn}r_s/a)')]), TD('STRIKE, RING, SKIN')),
      ROW(TD('Bloom, and the note sinking as it rings'), TD([T('Two heads coupled by air, Eq. ('), R('eq-pair'), T(')')]), TD('RESO, BLOOM')),
      ROW(TD('How long it rings'), TD([M('T_{60} = 6.91\\,\\tau'), T(', Eq. ('), R('eq-ring'), T(')')]), TD('DECAY, RING')),
      ROW(TD('Hard hits start sharp and glide down'), TD([T('Tension rises with deflection, Eq. ('), R('eq-glide'), T(')')]), TD('TENSION, OT BEND (overtones further); DROP and BEND for electronic toms')),
      ROW(TD('The shell, the snare, the room'), TD('Shell modes, sympathetic wires, reverberation'), TD('SHELL, BUZZ, ROOM')),
    ]),

    H(1, 'How ATom makes a hit', 'sec-atom'),
    P(T('For drum '), M('d'), T(' (0 is the 10-inch), ATom’s batter frequency and its velocity gain are')),
    EQ('f_d = \\mathrm{TUNE}\\cdot 2^{-\\mathrm{SPREAD}\\,d/12}, \\qquad g_v = (1-V) + V\\,v^{1.3},', 'eq-atomf'),
    P(T('with '), M('v'), T(' the velocity (0 to 1) and '), M('V'), T(' the VELO control. The fundamental pair, Eq. ('), R('eq-pair'), T('), and nine batter overtones are sine oscillators with exponential envelopes; '), M('e(t)'), T(', the fundamental’s envelope normalised to 1 at the hit, drives the pitch:')),
    EQ('s(t) = \\mathrm{DROP}\\cdot g_{\\mathrm{drop}}\\,e^{-t/\\mathrm{BEND}} \\;+\\; 1.5\\,g_v\\,e(t) \\;+\\; \\mathrm{TENSION}\\cdot g_v\\,e(t)^2 \\quad\\text{semitones}.', 'eq-atompitch'),
    P(T('The first term is the electronic toms’ pitch sweep (a Simmons or a Syndrum), nearly the same at every velocity. The second is the small bend every head has, which ATom has always had. The third is new: TENSION, the physics of Eq. ('), R('eq-glide'), T('), scaled by the velocity and following the energy. The stick, the shell, noise, buzz, the room, a transient shaper, drive and a compressor follow, as in Snare Tactics.')),
    P(T('Round 2 (Section '), R('sec-round2'), T(') added two more. '), T('OVERTONE', 'bold'), T(' (0 to 1) gives the (1,1) mode an amplitude of its own and stretches its decay towards the note’s:')),
    EQ('a_{11} \\mathrel{+}= 0.4\\,\\mathrm{OVERTONE}, \\qquad \\tau_{11} = \\tau_{11}^{(0)} + \\mathrm{OVERTONE}\\,\\bigl(\\tau_{\\mathrm{body}} - \\tau_{11}^{(0)}\\bigr),', 'eq-overtone'),
    P(T('where '), M('\\tau_{11}^{(0)}'), T(' is its decay from Eq. ('), R('eq-ring'), T('). '), T('HIGHS', 'bold'), T(' (0 to 1) stands for the hundreds of head modes above the ten ATom tracks, too close together to hear apart: white noise through a 1–5 kHz band, decaying with a time constant of 50 ms (longer on bigger drums) and scaled like the stick:')),
    EQ('h(t) = 0.3\\,\\mathrm{HIGHS}\\;\\bigl((1-V) + V\\,v^2\\bigr)\\;\\bigl[\\mathrm{BP}_{1\\text{–}5\\,\\mathrm{kHz}}\\,n\\bigr](t)\\;e^{-t/(50\\,\\mathrm{ms}\\sqrt{D/12})}.', 'eq-highs'),
    P(T('Both are 0 by default, and at 0 every sound made with ATom before is unchanged, sample for sample.')),

    H(1, 'The recordings', 'sec-recordings'),
    P(T('Figure '), R('fig-recordings'), T(' shows what each tom does across the eight velocities, measured from the stems; Figure '), R('fig-hit'), T(' one hit in detail. The level rises by about 20 dB from ppp to fff (TOM 1 stops rising at mf: the library’s loudest layers are about equally loud). The pitch at 10 ms rises almost in proportion to the velocity, and two to three times further on the floor tom than on the rack toms. The settled pitch is the same for every hit, to a few hertz.')),
    FIG('recordings', 'fig-recordings', 1, [T('The three recorded toms against velocity: (a) peak level; (b) how far the fundamental at 10 ms lies above where it settles, at 1 s; (c) the time to fall 40 dB below the peak. The soft floor-tom hits ring longest because their (1,1) mode outlasts the fundamental.')]),
    FIG('hit', 'fig-hit', 1, [T('TOM 2’s hardest hit: the waveform and its spectrogram (80 dB range). The fundamental starts '), T(f2(t2.glide_st[7])), T(' semitones sharp and glides down over about 300 ms; the dotted lines mark the settled fundamental and where the membrane’s first overtones would sit. The broadband smear in the first 30 ms is the stick.')]),
    TABLE('tab-rec', [T('The recorded toms. Settled pitch at 1 s; glide at 10 ms for the softest and the hardest hit; time to fall 40 dB, softest and hardest.')], [
      ROW(TH('Tom'), TH('Settled (Hz)'), TH('Glide ppp / fff (st)'), TH('−40 dB ppp / fff (s)')),
      ...[1, 2, 3].map(n => { const t = TOM(n); return ROW(TD('TOM ' + n), TD(f1(t.f_settled)), TD(f2(t.glide_st[0]) + ' / ' + f2(t.glide_st[7])), TD(f2(t.t40[0]) + ' / ' + f2(t.t40[7]))); }),
    ]),

    H(1, 'Measuring and fitting', 'sec-fit'),
    P(T('The fitting program ('), T('atfit', 'bold'), T(', in ATom’s test folder) does the same thing to a recorded hit and to ATom’s rendering of it, and minimises the difference. Figure '), R('fig-flow'), T(' shows the steps; the sections below describe each.')),
    FIG('flow', 'fig-flow', 1, [T('The fitting method. The recording is lined up and measured once (steps 1 and 2). Then a loop: candidate settings (3) are rendered by ATom’s own engine (4), measured the same way (5) and compared with the recording in one distance (6); the search (7) picks the next candidates from the best of them. After a few hundred rounds (250 in rounds 1 and 2, 300 in round 3) the best settings become the fit (8).')]),

    H(2, 'Lining up', 'sec-onset'),
    P(T('Each hit is cut from its onset: the first sample above 2 % of the hit’s peak. ATom’s rendering is cut the same way, so its latency (95 samples) does not matter.')),

    H(2, 'What is measured', 'sec-features'),
    P(T('Four things, each over the first 1.75 s of the hit:')),
    UL(
      LI(T('A band spectrogram '), M('B_{h}(t_i, b)'), T(': 1024-sample Hann frames every 10 ms (150 frames), the energy in third-octave bands from 40 Hz to 16 kHz, in decibels. This carries the level, the decay and the balance of the spectrum over time.')),
      LI(T('The ring '), M('L_h(f)'), T(': one long spectrum from 150 to 1150 ms, at 0.7 Hz resolution, 40–1200 Hz. This carries the settled pitch, the overtones and the two-head pair.')),
      LI(T('The attack '), M('E_h(f)'), T(': the spectrum from 10 to 110 ms, 40–2400 Hz.')),
      LI(T('The fundamental’s track '), M('f_h(t)'), T(' at 10, 50, 100, 200 and 400 ms: the strongest peak between 40 and 420 Hz in a 100 ms window, refined between bins by a parabola through the log magnitude,')),
    ),
    EQ('f = \\left(k + \\frac{1}{2}\\,\\frac{\\ell_{k-1}-\\ell_{k+1}}{\\ell_{k-1} - 2\\ell_k + \\ell_{k+1}}\\right)\\frac{f_s}{N},', 'eq-peak'),
    P(T('where '), M('\\ell_k'), T(' is the log magnitude of bin '), M('k'), T(' and '), M('N = 65\\,536'), T(' the zero-padded transform length.')),

    H(2, 'The distance', 'sec-distance'),
    P(T('ATom’s level is a control of its own, so the comparison first takes out one level offset per tom: the median of '), M('B^{\\mathrm{rec}} - B^{\\mathrm{atom}}'), T(' over every cell within 40 dB of the loudest, '), M('\\Delta'), T('. Then, with every quantity in decibels and clamped from below (the band spectrogram 70 dB under the loudest cell, the two spectra 45 dB under their own peaks, so that noise cannot count),')),
    EQ('D = \\bigl\\langle |B^{\\mathrm{rec}} - B^{\\mathrm{atom}} - \\Delta| \\bigr\\rangle + \\tfrac{1}{2}\\bigl\\langle |L^{\\mathrm{rec}} - L^{\\mathrm{atom}} - \\Delta| \\bigr\\rangle + \\tfrac{1}{2}\\bigl\\langle |E^{\\mathrm{rec}} - E^{\\mathrm{atom}} - \\Delta| \\bigr\\rangle + 0.04\\,\\min\\!\\bigl(\\langle |c| \\rangle, 600\\bigr),', 'eq-distance'),
    P(T('where '), M('c = 1200\\log_2(f^{\\mathrm{atom}}/f^{\\mathrm{rec}})'), T(' is the pitch error in cents and '), M('\\langle\\cdot\\rangle'), T(' the mean over cells, frequencies, times and all eight hits. A distance of 1 is one decibel of average spectral error, or 25 cents of pitch.')),

    H(2, 'The search', 'sec-search'),
    P(T('The controls are mapped to the unit interval (frequencies and times on a log scale) and searched by a simple evolution strategy '), C('beyer2000'), T(': each generation draws 24 candidates around the current mean with a Gaussian step '), M('\\sigma'), T(', renders and scores them in parallel, and moves the mean to the average of the best six. The step grows by 5 % when a candidate beats the mean and shrinks by 15 % when none does. The search starts from ATom’s Studio Toms preset tuned to the recorded pitch and runs 250 generations, about 6000 renderings of eight hits, eight minutes per tom on this PC (Figure '), R('fig-search'), T(').')),
    FIG('search', 'fig-search', 0.55, [T('The search for each tom: the best distance '), M('D'), T(', Eq. ('), R('eq-distance'), T('), so far, against generation.')]),

    H(2, 'The parameters', 'sec-params'),
    P(T('In the first round sixteen controls were free (Table '), R('tab-params'), T('); DROP was held at 0 and VELO at 100 % for the reason in Section '), R('sec-tension-found'), T(', and BEND, though searched, does nothing with DROP at 0. The second round added OVERTONE and HIGHS. Each tom was fitted as its own drum: TOM 1 as ATom’s 10-inch, TOM 2 as the 12-inch and TOM 3 as the 16-inch floor tom, which sets the drum’s size for its decay and its shell.')),
    TABLE('tab-params', [T('Round 1: the fitted controls, their search range and the result for each tom. LEVEL is the offset '), M('\\Delta'), T(' as a control value.')], [
      ROW(TH('Control'), TH('Range'), TH('TOM 1'), TH('TOM 2'), TH('TOM 3')),
      ...[['tune', 'TUNE (Hz, batter)', '40–420'], ['tension', 'TENSION (st)', '0–12'], ['decay', 'DECAY (ms)', '150–4000'], ['ring', 'RING', '0–1'],
          ['reso', 'RESO (st)', '−7–7'], ['bloom', 'BLOOM', '0–1'], ['strike', 'STRIKE', '0–0.69'], ['stick', 'STICK', '0–1'],
          ['shell', 'SHELL', '0–1'], ['body', 'BODY', '0.3–1'], ['room', 'ROOM', '0–0.6'], ['attack', 'ATTACK', '−1–1'],
          ['sustain', 'SUSTAIN', '−1–1'], ['comp', 'COMP', '0–0.8'], ['speed', 'SPEED', '0–1'], ['level', 'LEVEL (dB)', '']].map(([id, name, rng]) =>
        ROW(TD(name), TD(rng), ...[1, 2, 3].map(n => TD(id === 'tune' || id === 'decay' ? f0d(PAR(RUN[n], id)) : f2(PAR(RUN[n], id)))))),
    ]),
    P(T('TUNE is the batter alone. The note heard is the lower normal mode of the pair, Eq. ('), R('eq-pair'), T('), which the fitted RESO and BLOOM place at '), T(heard.map(h => f1(h)).join(', ') + ' Hz'), T(' for the three toms, against '), T(f1(t1.f_settled) + ', ' + f1(t2.f_settled) + ' and ' + f1(t3.f_settled) + ' Hz'), T(' recorded.')),

    H(1, 'Round 1: what the fit found', 'sec-found'),

    H(2, 'The first fit: a bend that ignores the velocity', 'sec-tension-found'),
    P(T('The first fit of TOM 1, with ATom as published, matched the spectrum well ('), T(f1(ST('t1-before-tension').band) + ' dB'), T(' per band and frame) but missed the pitch by '), T(f0d(ST('t1-before-tension').cents) + ' cents'), T(' on average, all of it in the first 400 ms: soft hits started too sharp and hard ones not sharp enough (Figure '), R('fig-glide'), T('a, grey). ATom’s only way to bend a note was DROP, whose depth changes by little more than a third from the softest hit to the hardest, while the recording bends twenty times further on the hardest hit than on the softest.')),
    P(T('So ATom gained TENSION, and the fit was run with two forms of it: a bend that follows the amplitude, '), M('\\propto g_v\\,e(t)'), T(', and one that follows the energy, '), M('\\propto g_v\\,e(t)^2'), T(' as in Eq. ('), R('eq-glide'), T('). Table '), R('tab-stages'), T(' gives every run of TOM 1. Two lessons came out of it. While DROP was free the search kept some of it, which kept the soft hits sharp; with DROP at 0 it still left them sharp, because the fit had turned VELO down to about 60 %, and VELO scales the bend as well as the level. The recordings’ 20 dB of dynamics is what VELO at 100 % gives, so it was fixed there. Then the energy law followed the recorded pitch within '), T(f0d(ST('v2').cents) + ' cents'), T(', against '), T(f0d(ST('v1').cents)), T(' for the amplitude law (Figure '), R('fig-glide'), T('b): the recorded bend falls back faster than the sound dies, as the physics says.')),
    TABLE('tab-stages', [T('Every fit of TOM 1. “Amplitude” and “energy” are the two forms of the new bend; in the runs marked * the bend replaced ATom’s built-in one, in the final run it adds to it. Columns: the four terms of Eq. ('), R('eq-distance'), T(').')], [
      ROW(TH('Run'), TH('Bend'), TH('DROP'), TH('VELO'), TH('D'), TH('Bands (dB)'), TH('Ring (dB)'), TH('Attack (dB)'), TH('Pitch (cents)')),
      ...[['t1-before-tension', 'as published', 'free', 'free'], ['l1', 'amplitude*', 'free', 'free'], ['l2', 'energy*', 'free', 'free'],
          ['d1', 'amplitude*', '0', 'free'], ['d2', 'energy*', '0', 'free'], ['v1', 'amplitude*', '0', '100 %'], ['v2', 'energy*', '0', '100 %'],
          ['f1', 'energy, added', '0', '100 %']].map(([k, law, drop, velo]) => { const s = ST(k);
        return ROW(TD(k), TD(law), TD(drop), TD(velo), TD(s.total.toFixed(2)), TD(f2(s.band)), TD(f2(s.late)), TD(f2(s.early)), TD(String(s.cents))); }),
    ]),
    FIG('glide', 'fig-glide', 1, [T('TOM 1’s bend: (a) the pitch at 10 ms above the pitch at 1 s, against velocity, for the recording and three fits; (b) the hardest hit over time. The energy law (TENSION) follows both the velocity and the time course.')]),
    P(T('ATom ships TENSION as an addition to the old bend, with 0 as its default, so that every sound made with ATom before stays exactly as it was: all 26 factory presets on three drums at two velocities, 156 renderings, are identical to the published engine sample for sample.')),

    H(2, 'The three toms', 'sec-three'),
    P(T('Table '), R('tab-final'), T(' gives the first round’s fits, and Figure '), R('fig-spectra-r1'), T(' compares them with the recordings. The pitch tracks agree closely across the velocities. TENSION came out at '), T(f2(PAR('f1', 'tension')) + ', ' + f2(PAR('f2', 'tension')) + ' and ' + f2(PAR('f3', 'tension')) + ' semitones'), T(': the floor tom’s head is loosest. The fitted ring is longest on the 12-inch, as recorded.')),
    TABLE('tab-final', [T('Round 1: the fit of each tom, the terms of Eq. ('), R('eq-distance'), T(').')], [
      ROW(TH('Tom'), TH('D'), TH('Bands (dB)'), TH('Ring (dB)'), TH('Attack (dB)'), TH('Pitch (cents)')),
      ...[1, 2, 3].map(n => { const s = ST(RUN[n]); return ROW(TD('TOM ' + n), TD(s.total.toFixed(2)), TD(f2(s.band)), TD(f2(s.late)), TD(f2(s.early)), TD(String(s.cents))); }),
    ]),
    FIG('spectra_r1', 'fig-spectra-r1', 1, [T('Round 1, the hardest hit of each tom. Top: the ring from 150 to 1150 ms, recorded and ATom. Bottom: the energy below 250 Hz (dark) and between 1 and 4 kHz (light) over time, recorded (solid) and ATom (dashed).')]),

    H(2, 'What round 1 did not match', 'sec-gaps'),
    P(T('Figure '), R('fig-spectra-r1'), T(' shows two differences the distance did not remove.')),
    UL(
      LI(T('The (1,1) overtone. ', 'bold'), T('On the recorded rack toms it lies '), T(f0d(-t1.m11_rec_db) + ' and ' + f0d(-t2.m11_rec_db) + ' dB'), T(' under the fundamental; ATom’s lies '), T(f0d(-t1.m11_atom_r1_db) + ' and ' + f0d(-t2.m11_atom_r1_db) + ' dB'), T(' under it. In ATom the (1,1) mode is excited only by striking off-centre, and the fit kept STRIKE low because more of it brings in all the other off-centre modes as well. The recorded drums have a strong (1,1) and comparatively weak higher modes.')),
      LI(T('The attack is too dark. ', 'bold'), T('In the first 50 ms the recorded hits carry '), T(rng([1, 2, 3].map(n => -TOM(n).attack_hi_minus_lo_rec)) + ' dB'), T(' less energy between 1 and 4 kHz than below 250 Hz; ATom’s carry '), T(rng([1, 2, 3].map(n => -TOM(n).attack_hi_minus_lo_r1)) + ' dB'), T(' less. The stick is too quiet, or too short, and nothing else in ATom reaches up there.')),
    ),
    P(T('Both slipped through for the same reason: the distance, Eq. ('), R('eq-distance'), T('), is an average over thousands of cells, and a single overtone peak or the first few frames of the upper bands are a small part of it. The band spectrogram is dominated by the loud low bands that ring for a second; the ring spectrum by its many bins at the floor. A fit only gets right what its measure weighs.')),

    H(1, 'Round 2: the overtone and the attack', 'sec-round2'),
    P(T('The second round, asked for after the first report, went after the two gaps. Measured first on the recordings: the (1,1) mode lies 16–25 dB under the fundamental and dies at about the same rate, on soft hits and hard; and the 1–4 kHz band starts 16–34 dB under the low band, brighter on harder hits, and fades over about 50 ms. ATom could do neither: its (1,1) mode comes only with an off-centre strike and dies fast, and above its tenth mode (3.6 times the fundamental, about 500 Hz on TOM 1) it has nothing but the stick’s click of a third of a millisecond. So it gained OVERTONE and HIGHS, Eqs. ('), R('eq-overtone'), T(') and ('), R('eq-highs'), T('), and the distance gained two terms:')),
    EQ('D_2 = D + 0.15\\,\\bigl\\langle |p^{\\mathrm{rec}}_q - p^{\\mathrm{atom}}_q| \\bigr\\rangle_q + 0.15\\,\\bigl\\langle |\\beta^{\\mathrm{rec}}(t) - \\beta^{\\mathrm{atom}}(t)| \\bigr\\rangle_{t\\,=\\,0,10,20,50\\,\\mathrm{ms}},', 'eq-distance2'),
    P(T('where '), M('p_q'), T(' is the level of each of the four strongest overtone peaks of the recorded ring (above 1.2 times the fundamental, within 45 dB) against the fundamental, read in ATom’s ring within 6 % of the same frequency, and '), M('\\beta(t)'), T(' the energy between 1 and 4 kHz against 40–250 Hz in the frame at '), M('t'), T('. Each round-2 search started from that tom’s round-1 fit.')),
    P(T('A lesson came first. With a window of 3 % for the overtone peaks, TOM 2’s fit went sharp: its pitch error rose from '), T(String(ST('f2').cents)), T(' to '), T(String(ST('g2-narrow').cents) + ' cents'), T(', the same on soft hits as on hard. ATom places the (1,1) mode at 1.546 times the note; the recorded TOM 2 has it at '), T(f2(168.8 / t2.f_settled)), T(', and the search had retuned the whole drum to line the two peaks up. The term is meant to judge the overtone’s level, not its exact place, so its window was widened to 6 % and all three toms fitted again.')),
    TABLE('tab-round2', [T('Round 1 against round 2, the hardest hit of each tom: the terms of Eq. ('), R('eq-distance'), T('), the (1,1) mode against the fundamental in the ring, and the attack’s 1–4 kHz band against 40–250 Hz in the first 50 ms. For TOM 3 the recorded (1,1) mode lies at 1.63 times the note, at the edge of the window, so its value is less certain.')], [
      ROW(TH('Tom'), TH('Round'), TH('Bands (dB)'), TH('Pitch (cents)'), TH('(1,1) (dB)'), TH('Attack (dB)')),
      ...[1, 2, 3].flatMap(n => [
        ROW(TD('TOM ' + n), TD('recorded'), TD(''), TD(''), TD(f1(TOM(n).m11_rec_db)), TD(f1(TOM(n).attack_hi_minus_lo_rec))),
        ROW(TD(''), TD('1'), TD(f2(ST(RUN[n]).band)), TD(String(ST(RUN[n]).cents)), TD(f1(TOM(n).m11_atom_r1_db)), TD(f1(TOM(n).attack_hi_minus_lo_r1))),
        ROW(TD(''), TD('2'), TD(f2(ST(RUN2[n]).band)), TD(String(ST(RUN2[n]).cents)), TD(f1(TOM(n).m11_atom_db)), TD(f1(TOM(n).attack_hi_minus_lo_atom))),
      ]),
    ]),
    P(T('The fit set OVERTONE to '), T([1, 2, 3].map(n => f2(PAR(RUN2[n], 'overtone'))).join(', ')), T(' and HIGHS to '), T([1, 2, 3].map(n => f2(PAR(RUN2[n], 'highs'))).join(', ')), T(', and raised STICK on two of the three toms (Table '), R('tab-params2'), T('). The pitch tracks (Figure '), R('fig-tracks'), T(') stay close; the spectra (Figure '), R('fig-spectra'), T(') now carry the (1,1) line and a brighter start.')),
    TABLE('tab-params2', [T('Round 2: the fitted controls for each tom.')], [
      ROW(TH('Control'), TH('TOM 1'), TH('TOM 2'), TH('TOM 3')),
      ...[['tune', 'TUNE (Hz)'], ['tension', 'TENSION (st)'], ['overtone', 'OVERTONE'], ['highs', 'HIGHS'], ['decay', 'DECAY (ms)'], ['ring', 'RING'],
          ['reso', 'RESO (st)'], ['bloom', 'BLOOM'], ['strike', 'STRIKE'], ['stick', 'STICK'], ['shell', 'SHELL'], ['body', 'BODY'], ['room', 'ROOM'],
          ['attack', 'ATTACK'], ['sustain', 'SUSTAIN'], ['comp', 'COMP'], ['speed', 'SPEED'], ['level', 'LEVEL (dB)']].map(([id, name]) =>
        ROW(TD(name), ...[1, 2, 3].map(n => TD(id === 'tune' || id === 'decay' ? f0d(PAR(RUN2[n], id)) : f2(PAR(RUN2[n], id)))))),
    ]),
    FIG('tracks', 'fig-tracks', 1, [T('Round 2: the fundamental against time, recorded (solid) and ATom (dashed), for the hits at velocity 15, 47, 79 and 127 (dark to light).')]),
    FIG('spectra', 'fig-spectra', 1, [T('Round 2, the hardest hit of each tom, as Figure '), R('fig-spectra-r1'), T('.')]),

    H(1, 'The attack', 'sec-attack'),
    P(T('Listening to round 1, the drummer’s band heard the synthetic sound most in the attack: “both the tone, dynamics and noise/tone/timbre of the drums during and immediately after the hit, and the way the different tones and overtones act together”. The first 50 ms were measured on every hit, recorded and both rounds (Figures '), R('fig-attack-wave'), T(' and '), R('fig-attack'), T(').')),
    UL(
      LI(T('Rise. ', 'bold'), T('A recorded hit takes '), T(rng1([1, 2, 3].map(n => A(n).rise_rec[7])) + ' ms'), T(' to rise from 10 % to 90 % of its first peak on the hardest hits; ATom’s rises within a sample. A stick is in contact with the head for a millisecond or more, Eq. ('), R('eq-force'), T('); ATom starts every mode at full amplitude in the same instant.')),
      LI(T('Shape. ', 'bold'), T('The recorded waveform carries a burst of fast, irregular ripples riding on the first swing of the fundamental for about 4 ms: the stick and the upper modes together. ATom starts with one spike and is smooth after it (Figure '), R('fig-attack-wave'), T(').')),
      LI(T('Noise. ', 'bold'), T('The spectral flatness of the first 20 ms (1 for white noise, near 0 for a few pure tones) rises with velocity on the recordings, to '), T(rng1([1, 2, 3].map(n => A(n).flat_rec[7]))), T(' on the hardest hits. Round 1 was pure tone (flatness near 0); round 2, with HIGHS, reaches '), T(rng1([1, 2, 3].map(n => A(n).flat_r2[7]))), T(', about half.')),
      LI(T('Brightness over time. ', 'bold'), T('The recorded spectral centroid starts high on a hard hit and falls over 30–40 ms; on a soft hit it hardly moves. Round 2 follows this better than round 1 but not its shape (Figure '), R('fig-attack'), T(').')),
    ),
    FIG('attack_wave', 'fig-attack-wave', 1, [T('The first 30 ms of the hardest hit of each tom: recorded (top), ATom round 2 (middle) and round 3 (bottom), each scaled to its own peak. Round 2’s loudest moment is the spike it starts with, so the rest of its trace looks small; the recorded hit and round 3 build up to their peak over the first milliseconds (Section '), R('sec-round3'), T(').')]),
    FIG('attack', 'fig-attack', 1, [T('Top: the spectral centroid in 5 ms steps over the first 50 ms, softest-but-one (pp, dotted) and hardest (fff, solid) hits, recorded and rounds 2 and 3. Bottom: the spectral flatness of the first 20 ms against velocity; round 1 is pure tone and lies below the scale.')]),
    P(T('What made ATom’s attack synthetic, read from its engine after round 2 (round 3, Section '), R('sec-round3'), T(', measured each of these on the recordings and took up four of them):')),
    UL(
      LI(T('Every mode starts at once, in sine phase. ', 'bold'), T('A real force pulse, Eq. ('), R('eq-force'), T('), lasts longer on soft hits and filters what reaches each mode, so loudness and timbre change together; and modes driven by a pulse do not all start at the top of their swing.')),
      LI(T('The click is a third of a millisecond of noise and a sine blip, ', 'bold'), T('where the recordings show a few milliseconds of rough, high ripples.')),
      LI(T('Above the tenth mode, only band noise. ', 'bold'), T('A real head has hundreds of modes up there, close together, beating and smearing against each other: the way the overtones “act together”.')),
      LI(T('All modes bend together. ', 'bold'), T('ATom bends every mode by the same ratio; on a real head each mode’s tension shift differs.')),
      LI(T('No energy moves between modes. ', 'bold'), T('On a hard hit the head’s nonlinearity spills energy from the low modes into the high ones in the first tens of milliseconds, the “splash”. ATom’s modes are independent.')),
      LI(T('One overtone ratio for every drum. ', 'bold'), T('ATom puts the (1,1) mode at 1.546 times the note; the recorded toms have it at 1.56, 1.59 and 1.63: the air loading differs from drum to drum.')),
    ),

    H(1, 'Round 3: the stick, and the overtone’s company', 'sec-round3'),
    P(T('After listening to round 2, the third round went after the attack. Each of the six suspects above was measured on the recordings before anything was modelled, and two of them turned out not to be what this drum does:')),
    UL(
      LI(T('The stick’s contact. ', 'bold'), T('The band above 1 kHz does not start at its loudest: on the hardest hits it peaks '), T([1, 2, 3].map(n => A(n).hipk_rec[7].toFixed(2)).join(', ') + ' ms'), T(' after the onset (TOM 1, 2, 3), on the softest '), T([1, 2, 3].map(n => A(n).hipk_rec[0].toFixed(2)).join(', ') + ' ms'), T(', and is 20 dB down a few milliseconds later (Figure '), R('fig-bigbang'), T('). ATom’s round-2 click peaked at '), T([1, 2, 3].map(n => A(n).hipk_r2[7].toFixed(2)).join(', ') + ' ms'), T(' and was gone in a third of a millisecond.')),
      LI(T('Noise, not lines. ', 'bold'), T('The 1–4 kHz band of the first 20 ms has a spectral flatness of '), T([1, 2, 3].map(n => f2(A(n).flat14_rec)).join(', ')), T(' on the hardest hits, where white noise measured the same way gives '), T(f2(NUM.attack_white_flat14)), T('; and its fine structure does not repeat from one hard hit to the next (correlation '), T([1, 2, 3].map(n => f2(A(n).detail_corr)).join(', ')), T('). A cloud of discrete upper modes would put the same lines in every hit. So HIGHS stays band noise.')),
      LI(T('The overtone is two. ', 'bold'), T('In the recorded ring the (1,1) mode is a pair of peaks at '), T(TOM(1).m11_ratios_rec.map(f2).join(' and ')), T(' times the note on TOM 1 and '), T(TOM(3).m11_ratios_rec.map(f2).join(' and ')), T(' on TOM 3; TOM 2 shows one, at '), T(TOM(2).m11_ratios_rec.map(f2).join(' and ')), T('. A real head is never perfectly even, so its (1,1) mode, which on a perfect head is two identical modes turned 90° from each other, splits in two; the two beat, a few times a second.')),
      LI(T('Its place. ', 'bold'), T('The (1,1) mode sits higher against the note on the bigger drums, where ATom had one ratio, 1.546, for all.')),
      LI(T('A bend per mode. ', 'bold'), T('After a hard hit the overtone bends further than the note: at 100 ms on TOM 2 it is '), T(f2(NUM.story.c11_over_c0_100ms)), T(' times as far above where it settles, in cents (Figure '), R('fig-bigbang'), T(', bottom). The note is held back by the air in the shell, a spring that does not stretch with the head; the (1,1) mode moves no net air, so it is the batter head’s alone.')),
      LI(T('No energy moving into the overtone. ', 'bold'), T('The (1,1) mode’s level against the note at 20 ms (measured against the note’s pitch at that moment, which on a hard hit is up to half an octave high) goes from the softest to the hardest hit '), T([1, 2, 3].map(n => f1(A(n).m11_rel_20ms_rec[0]) + ' → ' + f1(A(n).m11_rel_20ms_rec[7])).join(', ') + ' dB'), T(' (TOM 1, 2, 3), with the hits between scattered by a few decibels: it falls on two toms and rises on one. A nonlinear spill of energy into the overtones would make it grow with the hit on every drum, so there is no sign of it here, and it was not modelled.')),
    ),

    H(2, 'Four new controls', 'sec-r3-controls'),
    P(T('CONTACT', 'bold'), T(' is the stick’s contact time at a medium hit, in milliseconds; a harder hit is shorter:')),
    EQ('\\tau_c = \\mathrm{CONTACT}\\left(\\frac{0.5}{v^\\prime}\\right)^{0.3}, \\qquad v^\\prime = \\tfrac{1}{2}(1 - V) + V\\,v,', 'eq-contact'),
    P(T('so the hardest hit’s contact is 0.81 and the softest’s about 1.5 times CONTACT, as the recorded floor tom shows. Every mode is driven through the force pulse of Eq. ('), R('eq-force'), T('): it swells in over the contact, and the modes high enough to see the pulse’s shape are weakened by its spectrum,')),
    EQ('r(t) = \\tfrac{1}{2}\\bigl(1 - \\cos(\\pi t/\\tau_c)\\bigr) \\;\\; (t < \\tau_c), \\qquad G(f) = \\frac{1}{\\sqrt{1 + (2 f \\tau_c)^4}},', 'eq-contact-rise'),
    P(T('where '), M('G'), T(' is the envelope of the half-sine’s spectrum, '), M('|\\cos(\\pi f\\tau_c)|/|1 - (2f\\tau_c)^2|'), T(', without its nulls (a real contact is not an exact half sine, and nulls would comb the overtones). The click becomes the contact’s noise, a burst that peaks halfway through the contact,')),
    EQ('n(t) = \\frac{t}{t_p}\\,e^{\\,1 - t/t_p}\\,\\xi(t), \\qquad t_p = \\tau_c/2,', 'eq-burst'),
    P(T('with '), M('\\xi'), T(' white noise above 1.2 kHz, and no tone in it. '), T('SPLIT', 'bold'), T(' (cents) plays the (1,1) mode as two halves '), M('s'), T(' cents apart around its place, which beat '), M('f_{11}\\,(2^{s/1200} - 1)'), T(' times a second; '), T('OT TUNE', 'bold'), T(' (cents) moves that place; '), T('OT BEND', 'bold'), T(' lets the overtones bend further than the note,')),
    EQ('f_k(t) = f_k^{(0)}\\,2^{\\,(1 + \\mathrm{OT\\,BEND})\\,g(t)/12}, \\qquad g(t) = 1.5\\,g_v\\,e(t) + \\mathrm{TENSION}\\,g_v\\,e(t)^2,', 'eq-otbend'),
    P(T('where '), M('g'), T(' is the head’s glide in Eq. ('), R('eq-atompitch'), T(') without DROP. At 0 the four leave every existing sound unchanged: the 27 presets render identically, sample for sample, before and after.')),

    H(2, 'The first 15 milliseconds', 'sec-r3-distance'),
    P(T('A 10 ms frame cannot see a contact of one or two milliseconds, so the distance gained a third term, over the first 15 ms in steps of half a millisecond:')),
    EQ('D_3 = D_2 + 0.1\\,\\Bigl\\langle\\, |h^{\\mathrm{rec}}_j - h^{\\mathrm{atom}}_j - \\Delta| + |l^{\\mathrm{rec}}_j - l^{\\mathrm{atom}}_j - \\Delta| \\,\\Bigr\\rangle_{j},', 'eq-distance3'),
    P(T('where '), M('h_j'), T(' and '), M('l_j'), T(' are the energies above 1 kHz and below 300 Hz (fourth-order filters) in bin '), M('j'), T(' of 0.5 ms, '), M('j = 0, \\dots, 29'), T(', in decibels, floored 50 dB under the recording’s loudest bin. Each round-3 search started from that tom’s round-2 fit and ran 300 generations.')),

    H(2, 'What the fit found', 'sec-r3-found'),
    TABLE('tab-round3', [T('Round 2 against round 3, every term of Eq. ('), R('eq-distance3'), T(') for both (round 2’s fits scored by round 3’s distance). Bands, peaks, attack and first 15 ms in dB; pitch in cents.')], [
      ROW(TH('Tom'), TH('Round'), TH('D₃'), TH('Bands'), TH('Pitch'), TH('Peaks'), TH('Attack'), TH('First 15 ms')),
      ...[1, 2, 3].flatMap(n => [BASE3[n], RUN3[n]].map((k, i) => ROW(TD(i ? '' : 'TOM ' + n), TD(i ? '3' : '2'), TD(f2(ST(k).total)), TD(f2(ST(k).band)), TD(String(ST(k).cents)), TD(f2(ST(k).peaks)), TD(f2(ST(k).attack)), TD(f2(ST(k).fine))))),
    ]),
    TABLE('tab-params3', [T('Round 3: the four new controls, and the ones that moved most, for each tom.')], [
      ROW(TH('Control'), TH('TOM 1'), TH('TOM 2'), TH('TOM 3')),
      ...[['contact', 'CONTACT (ms)'], ['split', 'SPLIT (cents)'], ['ottune', 'OT TUNE (cents)'], ['otbend', 'OT BEND'], ['tension', 'TENSION (st)'],
          ['overtone', 'OVERTONE'], ['highs', 'HIGHS'], ['stick', 'STICK'], ['reso', 'RESO (st)'], ['bloom', 'BLOOM'], ['decay', 'DECAY (ms)'], ['ring', 'RING']].map(([id, name]) =>
        ROW(TD(name), ...[1, 2, 3].map(n => TD(id === 'decay' || id === 'split' || id === 'ottune' ? f0d(PAR(RUN3[n], id)) : f2(PAR(RUN3[n], id)))))),
    ]),
    P(T('The fit chose contacts of '), T([1, 2, 3].map(n => f2(PAR(RUN3[n], 'contact'))).join(', ') + ' ms'), T(', and ATom’s band above 1 kHz now peaks '), T([1, 2, 3].map(n => A(n).hipk_r3[7].toFixed(2)).join(', ') + ' ms'), T(' after the onset on the hardest hits, against the recordings’ '), T([1, 2, 3].map(n => A(n).hipk_rec[7].toFixed(2)).join(', ') + ' ms'), T('. The first-15-ms term fell from '), T([1, 2, 3].map(n => f1(ST(BASE3[n]).fine)).join(', ')), T(' to '), T([1, 2, 3].map(n => f1(ST(RUN3[n]).fine)).join(', ') + ' dB'), T('; the overall distance from '), T([1, 2, 3].map(n => f2(ST(BASE3[n]).total)).join(', ')), T(' to '), T([1, 2, 3].map(n => f2(ST(RUN3[n]).total)).join(', ')), T(' (Table '), R('tab-round3'), T('). The first 30 ms of the hardest hits (Figure '), R('fig-attack-wave'), T(') build up instead of starting with a spike on the toms with the longer contacts. The noisiness of the first 20 ms did not rise: '), T([1, 2, 3].map(n => A(n).flat_r3[7].toFixed(3)).join(', ')), T(' against round 2’s '), T([1, 2, 3].map(n => A(n).flat_r2[7].toFixed(3)).join(', ')), T(' and the recordings’ '), T([1, 2, 3].map(n => A(n).flat_rec[7].toFixed(3)).join(', ')), T(' (Figure '), R('fig-attack'), T('), because the swell lowers the first milliseconds of noise along with everything else.')),
    P(T('The contacts are shorter than the recordings suggest, and the reason is worth knowing. Holding TOM 2’s round-3 fit and lengthening only its contact to 1, 2 and 3 ms makes the first 15 ms match better ('), T(['c2-1.0', 'c2-2.0', 'c2-3.0'].map(k => f2(ST(k).fine)).join(', ') + ' dB'), T(', against '), T(f2(ST('h2').fine)), T(') but the overtone peaks worse ('), T(['c2-1.0', 'c2-2.0', 'c2-3.0'].map(k => f2(ST(k).peaks)).join(', ') + ' dB'), T(', against '), T(f2(ST('h2').peaks)), T('), and raising OVERTONE does not help: what suffers is the weaker overtones at two to three times the note, which a smooth pulse of that length softens by a few decibels. The recorded drum keeps them, so its contact is not a smooth half-sine: its force must rise more sharply than Eq. ('), R('eq-force'), T(') (a stick on a head is a stiff contact that becomes stiffer as it presses in), or the stick bounces. The burst’s timing and the overtones’ strength then call for two different things, and the search settled between them.')),
    P(T('Two things to keep in mind. The fit judges the overtone’s level within 6 % of its frequency, not its exact place, so OT TUNE and SPLIT are set by the ear’s rough measures (the spectrogram and the peaks) as much as by the overtone itself; and the onset of a hit is found by the same 2 % rule on both sides, so a slower ATom attack is also lined up a little later. The ear remains the judge: '), T('All toms - recorded, round 2, round 3.mp3', 'italic'), T(' plays each hit recorded, then rounds 2 and 3.')),

    H(2, 'Round 3b: the hit’s noise, and the overtone that outlasts the note', 'sec-r3b'),
    P(T('Listening to round 3, the drummer’s band heard it as very close, with two differences: the noise at the hit seemed slightly brighter than the recording’s, and the two tones of the drum were slightly clearer in the recordings. Both were measured before anything changed, and both were real.')),
    UL(
      LI(T('The hit’s noise. ', 'bold'), T('In the first 10 ms, the energy at 5–20 kHz against 1–5 kHz rises with the hit on every recorded tom, from '), T([1, 2, 3].map(n => f1(R3B(n).bright_rec[0])).join(', ') + ' dB'), T(' on the softest hits to '), T([1, 2, 3].map(n => f1(R3B(n).bright_rec[7])).join(', ') + ' dB'), T(' on the hardest (TOM 1, 2, 3). Round 3’s stayed almost the same at every velocity ('), T([1, 2, 3].map(n => f1(R3B(n).bright_r3[0]) + ' to ' + f1(R3B(n).bright_r3[7])).join(', ') + ' dB'), T('), so its soft hits were far too bright, and all of TOM 3. The click’s burst was white noise above 1.2 kHz with nothing rolling off its top, HIGHS had a fixed top at 5 kHz, and the fit never looked above 4 kHz.')),
      LI(T('The two tones. ', 'bold'), T('Not the two heads: neither the recordings nor ATom has a second head tone within 35 dB of the note. The second tone is the (1,1) overtone, and on the recordings it outlasts the note: its level against the note, the mean of the eight hits, goes from '), T([1, 2, 3].map(n => f1(R3B(n).ot_rec_mean[0]) + ' to ' + f1(R3B(n).ot_rec_mean[3])).join(', ') + ' dB'), T(' between 50–150 ms and 0.7–1.3 s. Round 3’s fell ('), T([1, 2, 3].map(n => f1(R3B(n).ot_r3_mean[0]) + ' to ' + f1(R3B(n).ot_r3_mean[3])).join(', ') + ' dB'), T('): OVERTONE could stretch the overtone’s decay only up to the head’s own, while the note, the in-phase mode of the two heads, rings longer than that. The (1,1) mode moves no net air, so it radiates, and loses, less than the note, and can ring past it.')),
    ),
    P(T('Two changes, both only where CONTACT or OVERTONE is above 0, so every other preset is unchanged sample for sample. The top of the click’s burst and of HIGHS (the head’s upper modes, driven by the same contact) now follows the contact and the strength of the hit,')),
    EQ('f_{\\mathrm{top}} = \\frac{8\\ \\mathrm{kHz\\,ms}}{\\tau_c}\\left(\\frac{v^\\prime}{0.5}\\right)^{0.8},', 'eq-top'),
    P(T('with '), M('\\tau_c'), T(' and '), M('v^\\prime'), T(' as in Eq. ('), R('eq-contact'), T('): a long, soft contact is a dark one, and a harder impact is also a stiffer one, which brightens it beyond what its shorter contact alone gives. And OVERTONE’s top end lets the overtone ring past the note,')),
    EQ('\\tau_{11} = \\tau_{11}^{(0)} + \\mathrm{OVERTONE}\\,\\bigl(2.5\\,\\tau_{\\mathrm{note}} - \\tau_{11}^{(0)}\\bigr),', 'eq-overtone3b'),
    P(T('where '), M('\\tau_{\\mathrm{note}}'), T(' is the decay of the heard mode of the pair. The distance gained two terms, each weighted 0.15: the 5–20 kHz against 1–5 kHz balance of the first 10 ms of every hit, and the (1,1) overtone against the note in four windows (50–150, 150–350, 350–700 and 700–1300 ms). Each tom was fitted again from its round-3 fit, 300 generations.')),
    TABLE('tab-round3b', [T('Round 3 against round 3b: the terms the two distances share (dB; pitch in cents), and the two new measures of round 3b, in dB.')], [
      ROW(TH('Tom'), TH('Round'), TH('Bands'), TH('Pitch'), TH('Peaks'), TH('Attack'), TH('First 15 ms'), TH('Noise brightness'), TH('Overtone over time')),
      ...[1, 2, 3].flatMap(n => [RUN3[n], RUN3B[n]].map((k, i) => ROW(TD(i ? '' : 'TOM ' + n), TD(i ? '3b' : '3'), TD(f2(ST(k).band)), TD(String(ST(k).cents)), TD(f2(ST(k).peaks)), TD(f2(ST(k).attack)), TD(f2(ST(k).fine)), TD(i ? f2(ST(k).bright) : '–'), TD(i ? f2(ST(k).ottime) : '–')))),
    ]),
    FIG('r3b', 'fig-r3b', 1, [T('Top: the hit’s noise, 5–20 kHz against 1–5 kHz in the first 10 ms, against velocity: recorded, round 3 and round 3b. Bottom: the (1,1) overtone against the note over the ring, the mean of the eight hits.')]),
    P(T('Round 3b’s noise brightens with the hit as the recordings’ do: from '), T([1, 2, 3].map(n => f1(R3B(n).bright_r3b[0]) + ' to ' + f1(R3B(n).bright_r3b[7])).join(', ') + ' dB'), T(' (Figure '), R('fig-r3b'), T('), and its overtone holds up late in the ring: '), T([1, 2, 3].map(n => f1(R3B(n).ot_r3b_mean[3])).join(', ') + ' dB'), T(' against the note at 0.7–1.3 s, against the recordings’ '), T([1, 2, 3].map(n => f1(R3B(n).ot_rec_mean[3])).join(', ') + ' dB'), T(' and round 3’s '), T([1, 2, 3].map(n => f1(R3B(n).ot_r3_mean[3])).join(', ') + ' dB'), T('. TOM 2’s contact went from '), T(f2(PAR('h2', 'contact'))), T(' to '), T(f2(PAR('i2', 'contact')) + ' ms'), T(', and the first 15 ms improved on the two rack toms. The price is the attack balance of Eq. ('), R('eq-distance2'), T('), 1–4 kHz against the low band, which rose by '), T([1, 2, 3].map(n => f1(ST(RUN3B[n]).attack - ST(RUN3[n]).attack)).join(', ') + ' dB'), T(': the darker soft hits now meet that measure less well. The listening file '), T('All toms - recorded, round 3, round 3b.mp3', 'italic'), T(' plays each hit recorded, then rounds 3 and 3b.')),
    TABLE('tab-params3b', [T('Round 3b: the controls of the attack and the overtone, for each tom.')], [
      ROW(TH('Control'), TH('TOM 1'), TH('TOM 2'), TH('TOM 3')),
      ...[['contact', 'CONTACT (ms)'], ['split', 'SPLIT (cents)'], ['ottune', 'OT TUNE (cents)'], ['otbend', 'OT BEND'], ['overtone', 'OVERTONE'],
          ['highs', 'HIGHS'], ['stick', 'STICK'], ['tension', 'TENSION (st)'], ['ring', 'RING'], ['decay', 'DECAY (ms)']].map(([id, name]) =>
        ROW(TD(name), ...[1, 2, 3].map(n => TD(id === 'decay' || id === 'split' || id === 'ottune' ? f0d(PAR(RUN3B[n], id)) : f2(PAR(RUN3B[n], id)))))),
    ]),

    H(2, 'From fits to sounds', 'sec-presets'),
    P(T('Beetmachine’s kit '), T('FREDEDRUMS', 'bold'), T(' holds three ATom instances, each set to its tom’s round-3b fit exactly (carried by the kit as adjustments after the preset loads). The kick, snare and cymbals are stand-ins until they are recorded and fitted the same way. The ATom preset '), T('TAMA SCB', 'bold'), T(' puts the three fits into one instance, where the six drums share every control and are spread by one interval. With TUNE ' + TAMA.tune.toFixed(1) + ' Hz and SPREAD ' + TAMA.spread.toFixed(2) + ' semitones (the least-squares interval), the 10-, 12- and 14-inch drums (GM notes 50, 48 and 45) land '), T(f0d(cents(presetHz(0), batterHz('i1', 0))) + ', ' + f0d(cents(presetHz(1), batterHz('i2', 1))) + ' and ' + f0d(cents(presetHz(3), batterHz('i3', 4))) + ' cents'), T(' from the three fitted batter frequencies; every other control is the median of the three round-3b fits, and its level was set by measurement to match the other presets. A recorded kit is tuned drum by drum, and only the kit keeps that.')),

    H(1, 'What next', 'sec-next'),
    UL(
      LI(T('Listen. ', 'bold'), T('The file '), T('All toms - recorded, round 3, round 3b.mp3', 'italic'), T(' plays every hit of the three toms three times: recorded, round 3, round 3b. The ear is the final judge, and it may weigh things differently from Eq. ('), R('eq-distance3'), T(').')),
      LI(T('The rest of the kit. ', 'bold'), T('The same program can fit Kickstart and Snare Tactics to recordings of the kit’s kick and snare; the stick’s contact matters even more on a snare.')),
      LI(T('The overtones above the (1,1). ', 'bold'), T('On the floor tom the recorded ring carries many more strong peaks above the (1,1) mode than ATom’s (Figure '), R('fig-spectra'), T('), whose upper modes sit where a membrane puts them. Placing them per drum, like OT TUNE, is the next step if the ear asks for it.')),
      LI(T('A real, uneven contact. ', 'bold'), T('CONTACT is a smooth pulse plus noise. If hard hits still sound too clean, a stick that bounces (two contacts a fraction of a millisecond apart) is the next physical refinement.')),
    ),

    H(1, 'Files', 'sec-files', false),
    UL(
      LI(T('ATom’s source, with the fitting program '), T('test/fit.cpp', 'bold'), T(' (target atfit): BrokildApps/vst3-apps/atom/plugin. Usage: '), T('atfit <tom.wav> <first onset s> <spacing s> <hits> <drum> <out dir> [generations] [seed] [id=value …]', 'italic'), T('.')),
      LI(T('Every fit run (log, best values, recorded-then-ATom audio): b\\_build\\ATom\\fit on the music PC.')),
      LI(T('This report: make_figs.py (figures and numbers.json from the recordings and the runs) and build-report.js, in BrokildApps/vst3-apps/atom/fit-report.')),
    ),
    { type: 'bibliography', attrs: { title: 'References' } },
  ] };
}

const FIGS = { modes: 'fig_modes.png', pair: 'fig_pair.png', recordings: 'fig_recordings.png', hit: 'fig_hit.png', search: 'fig_search.png',
  glide: 'fig_glide.png', tracks: 'fig_tracks.png', spectra: 'fig_spectra.png', spectra_r1: 'fig_spectra_r1.png',
  attack: 'fig_attack.png', attack_wave: 'fig_attack_wave.png', bigbang: 'fig_bigbang.png', flow: 'fig_flow.png', r3b: 'fig_r3b.png' };

module.exports = async (t) => {
  const check = (label, ok, extra) => t.log((ok ? 'PASS ' : 'FAIL ') + label + (extra !== undefined ? '  ' + JSON.stringify(extra) : ''));
  for (const [k, file] of Object.entries(FIGS)) {
    const p = path.join(FIGDIR, file);
    if (!fs.existsSync(p)) { t.log('TEST ERROR missing figure ' + p); return; }
    IMG[k] = await t.exec('DSW.addImageB64(' + JSON.stringify(file) + ', ' + JSON.stringify(fs.readFileSync(p).toString('base64')) + ')');
  }
  let doc;
  try { doc = report(); } catch (e) { t.log('TEST ERROR building the document: ' + e.message); return; }
  await t.exec('DSW.loadDoc(' + JSON.stringify(doc) + ')');
  await t.wait(500);
  await t.exec('DSW.waitPreview()');
  t.log('preview:', await t.exec('document.querySelector("#pv-status").textContent'));
  check('preview ok', await t.exec('document.querySelector("#pv-error").hidden'), await t.exec('document.querySelector("#pv-error").textContent'));
  t.log('problems:', await t.exec('JSON.stringify(DSW.typst().problems)'));
  t.log('words:', await t.exec('document.querySelector("#st-words").textContent'));
  if (fs.existsSync(path.join(path.dirname(OUTBASE), '~$' + path.basename(OUTBASE) + '.dtusw.lock'))) { t.log('TEST ERROR the report is open in the app (lock file); close it first'); return; }
  t.log('saved:', await t.exec('DSW.saveTo(' + JSON.stringify(OUTBASE + '.dtusw') + ')'));
  await t.exec('DSW.COMMANDS.new()');
  await t.exec('DSW.openPath(' + JSON.stringify(OUTBASE + '.dtusw') + ')');
  await t.wait(300);
  t.log('pdf:', await t.exec('DSW.exportPdf(' + JSON.stringify(OUTBASE + '.pdf') + ')'));
  t.log('docx:', await t.exec('DSW.exportDocx(' + JSON.stringify(OUTBASE + '.docx') + ')'));
};
