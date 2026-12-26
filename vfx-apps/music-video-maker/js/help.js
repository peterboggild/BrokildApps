/* The explanations: a word on whatever is under the mouse, "What is this?" for a finger, and a tour that is done with one's own hands.
   All texts are here. What has no text of its own is told by what it stands in. */
const BY_ID = {
  toProjects: ['Projects', 'Your videos. Open another, begin a new one, or save this one as a file to take along.'],
  toRender: ['Render', 'Makes the finished video: choose the size, then save or share it.'],
  toKeys: ['Keys', 'All the keys that make work quicker.'],
  play: ['Play', 'Plays from the playhead. Split also works while it plays: tap along with the music.'],
  orig: ['Without the effects', 'Hold it down to see the picture as it was filmed.'],
  cam: ['Camera', 'When it is lit, dragging on the picture turns the fractal and the wheel comes closer. When it is not, dragging moves the clip.'],
  clock: ['The time', 'Where the playhead is, and how long the video is. Press it to go to the start.'],
  home: ['To the start', 'Puts the playhead at the beginning.'],
  undo: ['Undo', 'Takes back the last thing you did, up to 100 steps.'], redo: ['Redo', 'Does again what you took back.'],
  ripple: ['Ripple', 'On: everything after an edit moves along, so nothing gets a hole. Off: each clip moves by itself, and deleting one leaves a gap.'],
  snap: ['Snap', 'On: what you drag lands on the beat. The number is the step; zoom in for smaller ones. How it snaps is chosen under Grid.'],
  zoomIn: ['Zoom in', 'Closer, for smaller steps.'], zoomOut: ['Zoom out', 'Further away, to see more of the song.'],
  zoom1: ['Zoom', 'Back to the ordinary size.'], whole1: ['The whole canvas', 'Shows all of the picture again.'],
  fold: ['Fold', 'Hides the song lane to make room, and shows it again.'],
  grip: ['Size and turn', 'Drag it to make what is chosen larger or smaller, and to turn it.'],
  add: ['Add clips', 'Choose clips and photos. They are laid one after the other.'], addFractal: ['Start with a fractal', 'A moving shape that follows the song. No clips are needed.'],
  demo: ['Example material', 'Two small clips and a song made here, to try things on.'],
  sizer: ['Height of the timeline', 'Drag it up or down. Double-click for the ordinary height.'], wider: ['Width of the tools', 'Drag it sideways. Double-click for the ordinary width.'],
  tap: ['Tap the beat', 'Play the song and press here on every beat. The tempo follows your taps.'],
  lost: ['Clips that are missing', 'The project knows these clips, but not where they are now. Pick them again and everything is as it was.'], toHelp: ['Help', 'The tour, and what each thing does.']
};
const TOOLS = {
  Add: 'Another clip, photo, song, text, fractal, or an effect of its own on a lane.', Split: 'Cuts what is under the playhead in two. While the song plays, tap it along with the beat.',
  Song: 'The song: how loud it is, its tempo, its bars and where the video starts in it.', 'Add song': 'The tempo, the beats and the bars are found by themselves.', Change: 'Choose another one here.',
  Filters: 'What it seems to be filmed with: tape, old film, bad cameras, dark worlds. It covers what is chosen, or the whole video when nothing is.', FX: 'Effects that move, many of them with the beat. Up to several at a time, on what is chosen or on the whole video.',
  Canvas: 'The shape of the video, and what happens to clips of another shape.', Looks: 'Ready-made sets of filter, effects and colour. Save your own here.', Clips: 'All clips in order. Move them up or down.', Finish: 'Brightness, contrast, hue and the rest over everything, last of all. Each can change over time.',
  Grid: 'What things snap to, and how later clips move along.', Transitions: 'How one clip becomes the next.', Speed: 'Slower, faster, or changing along a curve that can hit the beat.',
  Slip: 'Another part of the same footage, in the same place and just as long.', Sound: 'The clip’s own sound: how loud, or off.', Place: 'Where in the picture, how large, and how it is turned. Two fingers on the picture do the same.',
  Movement: 'Lets a photo slowly grow or shrink.', Delete: 'Takes it away. Undo brings it back.', Copy: 'The same once more, right after it.', Lift: 'Takes the clip up to a lane, on top of the others.',
  Text: 'The words, the letters and the colours.', Words: 'The words, the letters and the colours.', Blend: 'How it mixes with what lies below, and how much of it is seen.', Fades: 'How it comes in and goes out.', Shape: 'Which fractal it is.', Form: 'What the shape is made of.', Combine: 'A second shape, put together with the first: melted, cut out, carved, and more.',
  Colours: 'Its colours, light and background.', Camera: 'How it moves by itself.', Beat: 'What the music does to it.', Try: 'Plays just this place.', Lock: 'This cut stays where it is, whatever is moved before it.', Locked: 'Press to let the cut move again.',
  Close: 'Closes the gap: what follows moves up.', Level: 'How loud the song is.', Tempo: 'Beats a minute. Correct it here if the click misses the music.', Bars: 'The time signature, and where each bar begins.', Start: 'Where in the song the video begins.', 'Back': 'Choose nothing: then the tools are for the whole video.'
};
const SETS = { // sliders and choices, by their name
  Strength: 'How much of it there is.', Opacity: 'How much of it is seen.', Size: 'How large.', Turn: 'Turns it.', Length: 'How long the transition takes, in beats.', Exactly: 'The same, freely.',
  'Kick with': 'What in the music gives the effect its push: every bar, beat or drum hit, or the bass, the mids or the highs as they come and go.', Follows: 'Which part of the music moves it. Level is all of it; Bass, Mids and Highs are parts of it.',
  'How far': 'How much the music moves it, up or down.', Reacts: 'Quick jumps with each sound. Slowly swells with the song.', Between: 'How it goes from one marker to the next.',
  'Snap to': 'Zoom: the lines you see. Beat and Bar: always those. Hit: the drum hits in the song.', 'Beat split in': 'Halves for straight music, thirds for shuffle and triplets.', 'Ripple moves': 'Whole bars keeps later cuts on the same beat of the bar.',
  'Clips that differ': 'Fill cuts the edges off, Fit leaves black, Blurred edges fills the rest with the clip itself.', Preview: 'How fine the picture is while you edit. It does not change the finished video.',
  'Made by': 'The browser makes the video anywhere. This PC uses a small program for Windows: quicker, and with more kinds of files.', Format: 'H.264 plays everywhere. HEVC and AV1 are smaller. ProRes and DNxHR are large, for editing on in another program.',
  Quality: 'High makes a larger file with fewer traces of compression.', 'Frames a second': '30 suits most clips. 24 looks like cinema, 60 is smoothest.', 'How much': 'The speed test makes ten seconds, to see how long all of it will take.', Fractals: 'Finer takes longer.',
  'Whole-video look': 'Whether the look on the whole video also covers this.', Movement: 'A photo that moves a little feels alive.', How: 'Melt: the two grow together. Cut out: B is taken away from A. Carve: B is pressed into A’s surface. Raise: B stands out from it. Shared: only where both are. Between: A on its way to becoming B.', 'B stands': 'Once, in a row over the ground, or in all directions.', 'Settings of': 'Which of the two shapes the sliders below are for.', Softness: 'How far the two melt together.', 'Soft edge': 'Sharp or rounded where the two meet.', Depth: 'How deep B goes into A.', Height: 'How far B stands out from A.', 'From A to B': 'With a marker at each end, one shape becomes the other.', 'Size of B': 'How large the second shape is beside the first.', 'B thicker': 'Makes thin parts of B stouter.', 'B’s own colours': 'How far B’s colours lie from A’s.',
  'Behind it': 'See-through lays the fractal on top of your clips.', Moves: 'How the camera moves.', 'One turn in, bars': 'How long one turn takes.',
  Feel: 'A starting point for how it answers the music. The sliders below fine-tune it.', Tempo: 'Beats a minute. ÷2 and ×2 are for when it was found at half or double.', 'Shift the beat': 'If the clicks come a little early or late.', 'Tap the beat': 'Tap along if the tempo is wrong.',
  'Time signature': 'How many beats in a bar. It can change along the song.', 'Where it holds': 'The whole song, or from the bar at the playhead until the next change.', 'First of the bar': 'If the bars begin on the wrong beat.', 'Start at bar': 'The bar of the song where the video begins.', Clips: 'Copies open at once but take room. Pointing takes none, but the clips must stay where they are.', Shape: '9:16 for phones, 16:9 for YouTube and television.'
};
const BUTTONS = {
  'Add clips': BY_ID.add[1], 'Change song': 'Another song. The edit stays.', 'Add song': TOOLS['Add song'], 'Add a fractal': 'A fractal as a clip after the last one.', 'Clip on top': 'A clip or photo on a lane above, from the playhead.', 'Text on top': 'Words over the picture, from the playhead.',
  'Effect on top': 'An effect on a lane of its own: it covers all below it, for as long as it lasts.', 'Fractal on top': 'A see-through fractal over your clips.', 'For a part of the video only': 'Lays the effect on a lane, where you give it a beginning and an end.',
  Click: 'A click on every beat, to hear whether the tempo is right.', Reset: 'As it was to begin with.', Remove: 'Takes this effect off.', '☆': 'Favourites come first in the list.', '★': 'One of your favourites. Press to take it out.', 'Save look': 'Keeps this filter, effects and colours under a name.',
  'Swap A and B': 'The first shape becomes the second, and the second the first.', 'Surprise me': 'Something new by chance. Undo takes you back.', 'As it was': 'The shape as it was to begin with.', 'Marker here': 'Keeps this value at this moment. Another marker elsewhere, and it changes between them.', 'Play in a loop while you set it': 'Plays two bars over and over, so you hear and see what you change.',
  'Save as a file': 'Clips, song and edit in one file, for another phone or PC, or to keep.', 'Open a file': 'A project saved as a file.', 'Make a copy': 'A second one to try something else on.', New: 'An empty project. This one is kept.', 'Copy report': 'What Claude needs to know when something does not play.',
  'Look for Syn++': 'Asks this computer whether the program is open.', Smoother: 'Slow motion without stutter: Syn++ on this PC makes the pictures in between. It must be open.', 'Get it for Windows': 'Syn++, a small program: it makes the video on this PC, up to 4K, and makes slow motion smoother.', 'Render the video': 'Starts it.', 'Land on beat': 'Moves the curve so that its change hits the beat.', 'All like this': 'Gives all clips this place and size.', 'Close the gap': TOOLS.Close, 'Remove marker': 'Takes this marker away.', '‹': 'The one before.', '›': 'The next one.', '↑': 'Earlier in the video.', '↓': 'Later in the video.',
  Clear: 'Takes filter, effects and colours off.', Use: 'Wears this look.', 'Open looks from a file': 'Looks saved on another device, or from a friend.', 'Save my looks as a file': 'To take them to another device.', 'Use for all': 'Gives every cut this transition.',
  'Whole song': 'The time signature holds from beginning to end.', Try: 'Plays just this place.', Normal: 'As it was filmed.', Ramp: 'Fast on every beat, bar or hit, then slow until the next: How much sets how slow, How long how much of the way it takes to slow down.', 'Skip ahead': 'On every beat, bar or hit the clip jumps ahead: How much sets how far.', Hold: 'On every beat, bar or hit the picture stands still for a while and then catches up: How long sets for how long.', 'Half speed': 'Slow motion.', Double: 'Twice as fast.', Drop: 'Fast, then slow: for the moment the song drops.', Freeze: 'Runs, stands still, and runs on.', Pulse: 'Fast and slow in turn.',
  'Speed up': 'Begins slowly and ends fast.', 'Slow down': 'Begins fast and ends slowly.', Fit: 'All of the picture is seen.', Fill: 'It covers the whole canvas.', Centre: 'Back to the middle.', Outline: 'A line round the letters, so they are seen on anything.', Box: 'A dark box behind the words.'
};
const LINE = {
  song: ['The song', 'Its sound, with the beats as lines. Tap it for level, tempo, bars and start.'], clip: ['A clip', 'Tap it to choose it: the tools are then for it alone. Hold and drag to move it. Drag it up to lay it on a lane.'],
  edge: ['An edge', 'Drag it to show more or less of the clip. The footage itself is never lost.'], cut: ['The border between two clips', 'Drag it to move the cut. Tap it to choose a transition.'], fade: ['Length of the transition', 'Drag it to make the transition longer or shorter.'],
  layer: ['Something on top', 'It lies over the clips below. Drag it anywhere, and drag its ends.'], lane: ['The lanes', 'For what lies on top: clips, photos, text, fractals and effects. Drag a clip up here. The + on the left adds a lane.'], whole: ['On the whole video', 'The filter and effects that are on from beginning to end. Press it to change them.'], gap: ['A gap', 'Black in the video. Tap it to close it.'],
  bars: ['The bars of the song', 'Press or drag here to move the playhead.'], bar: ['Moving along', 'Drag to see another part of the song.'], none: ['Beside the clips', 'Tap here to choose nothing. Then the tools are for the whole video.']
};
const IN = { // what a thing stands in, when it has no words of its own
  Filters: 'A setting of this filter. Drag it and watch the picture.', FX: 'A setting of this effect. Drag it and watch the picture.', Looks: 'Tap a look to wear it.', Shape: 'A fractal, or a ready-made pair of two. Tap it to use it.', Combine: 'The second shape, B. Tap it to put it together with the first.', Form: 'A setting of the shape. Drag it and watch the picture.', Colours: 'A setting of the colours.',
  Camera: 'A setting of the movement.', Beat: 'How strongly the music does this.', Speed: 'Drag the points of the curve: up is faster, down is slower.', Transitions: 'A way from this clip to the next. Tap it to see it.'
};

const zone = (line, x, y) => {
  if (line.tall && y > line.c.clientHeight - 14) return 'bar'; if (line.tall && y < 23) return 'bars';
  const it = line.itemAt(x, y); if (it) return it.edge ? 'edge' : 'layer';
  if (line.edgeNear(x, y)) return 'fade'; const n = line.cutNear(x, y); if (n) return n.at === 'both' ? 'cut' : 'edge';
  const [w] = line.what(x, y); if (['clip', 'gap', 'song', 'whole'].includes(w)) return w; return y < line.cy ? 'lane' : 'none';
};
/* What there is to say of the thing at this place: its name, a sentence, where it is, and what would be pressed. */
export function about(n, x, y, line) {
  if (!n || !n.closest || n.closest('.help')) return null;
  if (n.id === 'line') { const r = n.getBoundingClientRect(), z = zone(line, x - r.left, y - r.top); return { key: 'line ' + z, name: LINE[z][0], text: LINE[z][1], box: new DOMRect(x - 14, y - 14, 28, 28) }; }
  const own = n.closest('button,select,input,.slide,.seg,.clip,textarea,[role=separator],#lost,#speed,.keylane,#grip'), at = own || n, say = (name, text, e = at) => ({ key: name + text, name, text, box: e.getBoundingClientRect(), press: e.matches('button') && !e.disabled && e.id !== 'orig' ? e : null });
  const id = at.closest('[id]') && at.closest('[id]').id; if (own && BY_ID[at.id]) return say(...BY_ID[at.id]); if (id === 'lost') return say(...BY_ID.lost);
  if (at.closest('#tabs')) { const t = at.closest('button'); if (!t) return null; const name = t.textContent.trim(); return t.className === 'back' ? say('‹ ' + name, TOOLS.Back) : say(name, TOOLS[name] || t.title); }
  const tab = n.closest('#panel') ? n.closest('#panel').dataset.tab : '', word = (e) => (e ? e.textContent.trim() : '');
  if (at.matches('.mark')) return say('Change it along the song', 'Lets this setting follow the music, or change from one marker to the next.');
  if (at.closest('.keylane')) return say('Markers', 'Each point is a value at a moment. Drag them; up is more.'); if (at.id === 'speed') return say('Speed', IN.Speed);
  const s = at.closest('.slide'); if (s) { const name = word(s.querySelector('span')); return say(name, SETS[name] || IN[tab] || 'Drag it and watch the picture.', s); }
  const g = at.closest('.seg'); if (g) { const name = g.getAttribute('aria-label') || '', e = at.closest('button') || g; return SETS[name] ? { ...say(name, SETS[name], e), box: g.getBoundingClientRect() } : null; }
  if (at.matches('.tile')) { const name = word(at); return say(name, name === 'Colour' ? 'Brightness, contrast, warmth and more. It works together with a filter.' : { Filters: 'A filter: tap it to use it, once more for its settings.', FX: 'An effect: tap it to add it. The number is its place in the row.' }[tab] || IN[tab] || ''); }
  if (at.matches('.clip')) return say('A clip', 'Tap it to choose it and go there.' + (at.draggable ? ' Drag it to another place in the order.' : ''));
  if (at.matches('.level *') && at.matches('button')) return say('Mute', 'Silent, and back to the level it had.'); if (at.id === 'fromHere') return say('From this bar', 'The time signature changes at the playhead and holds until the next change.');
  if (at.matches('select')) { const t = { Text: ['Letters', 'The kind of letters.'], Blend: ['Blend', 'Normal covers what lies below. Screen and Add light show only what is bright, Multiply only what is dark.'] }[tab]; if (t) return say(...t); }
  if (at.matches('button')) { const name = word(at); if (BUTTONS[name]) return say(name, BUTTONS[name]); const l = at.closest('.row') && word(at.closest('.row').querySelector('.lab')); if (SETS[l]) return say(l, SETS[l]); if (at.title && at.title !== name) return say(name || at.title, name ? at.title : ''); return null; }
  if (at.matches('select,input') && SETS[at.getAttribute('aria-label')]) return say(at.getAttribute('aria-label'), SETS[at.getAttribute('aria-label')]);
  if (n.closest('#screen') && !n.closest('#empty,#cover,#ends')) return { key: 'screen', name: 'The picture', text: matchMedia('(pointer:coarse)').matches ? 'Tap something in it to choose it. Then one finger moves it, and two make it larger and turn it. With nothing chosen, two fingers zoom.' : 'Click something in it to choose it, then drag to move it. Ctrl and the wheel zoom.', box: new DOMRect(x - 14, y - 14, 28, 28) };
  return null;
}

/* q: { S, line, player, chosen, free (choose nothing), newDoc } */
export function helper(q) {
  const { S, line, player } = q, $ = (id) => document.getElementById(id), coarse = matchMedia('(pointer:coarse)').matches;
  const make = (tag, cls, ...kids) => { const e = document.createElement(tag); e.className = cls; e.append(...kids); return e; }, button = (t, fn, cls = '') => { const b = make('button', cls, t); b.type = 'button'; b.onclick = fn; return b; };
  const ring = make('div', 'help ring'), card = make('div', 'help card'), box = make('div', 'help ask'); for (const e of [ring, card, box]) { e.hidden = true; document.body.append(e); }
  card.setAttribute('role', 'status'); box.setAttribute('role', 'dialog'); box.setAttribute('aria-label', 'Help');
  let tips = true; try { tips = localStorage.getItem('mv-tips') !== 'off'; } catch { /* not allowed to remember */ }

  /* The card beside a place, never on it if there is room, and never outside the window. */
  function put(e, r) {
    const w = e.offsetWidth, h = e.offsetHeight, m = 8, below = r.bottom + 12 + h < innerHeight - m, above = r.top - 12 - h > m;
    e.style.left = Math.round(Math.max(m, Math.min(innerWidth - w - m, r.left + r.width / 2 - w / 2))) + 'px';
    e.style.top = Math.round(above && (coarse || !(below && r.top < innerHeight * 0.4)) ? r.top - 12 - h : below ? r.bottom + 12 : Math.max(m, (r.top + r.bottom) / 2 > innerHeight / 2 ? m : innerHeight - h - m)) + 'px';
  }
  /* On a phone the timeline stays free during the tour, for there one works. */
  function free(e) { const a = $('strip').getBoundingClientRect(), b = e.getBoundingClientRect(); if (coarse && b.bottom > a.top && b.top < a.bottom) e.style.top = Math.max(8, a.top - e.offsetHeight - 8) + 'px'; }
  const hoop = (r) => { ring.hidden = !r; if (r) Object.assign(ring.style, { left: r.left - 4 + 'px', top: r.top - 4 + 'px', width: r.width + 8 + 'px', height: r.height + 8 + 'px' }); };

  // ---------- a word under the resting mouse ----------
  let rest = 0, shown = '', still = [0, 0]; const seen = new Set();
  const hush = () => { clearTimeout(rest); if (shown) { shown = ''; if (!mode) card.hidden = true; } };
  addEventListener('pointermove', (e) => {
    if (e.pointerType !== 'mouse' || mode || !tips) return;
    if (e.buttons) { hush(); return; } if (shown && Math.hypot(e.clientX - still[0], e.clientY - still[1]) < 6) return;
    const a = about(e.target, e.clientX, e.clientY, line); if (!a || !a.text) { hush(); return; }
    for (let n = e.target; n && n !== document.body; n = n.parentElement) if (n.title) n.title = ''; // not the browser's own as well
    if (a.key === shown) return; hush();
    const once = /^(line|screen)/.test(a.key); if (once && seen.has(a.key)) return; // where one works all the time it is said once
    rest = setTimeout(() => { if (mode || S.busy || player.playing) return; if (once) seen.add(a.key); shown = a.key; still = [e.clientX, e.clientY]; card.replaceChildren(make('b', '', a.name), make('p', '', a.text)); card.className = 'help card tip'; card.hidden = false; put(card, a.box); }, once ? 1100 : 650);
  });
  for (const n of ['pointerdown', 'wheel', 'keydown', 'blur']) addEventListener(n, hush, true); document.documentElement.addEventListener('pointerleave', hush);

  // ---------- "What is this?" ----------
  let mode = null, from = null, pressing = false;
  function end() { mode = null; document.body.classList.remove('asking'); card.hidden = ring.hidden = box.hidden = true; clearInterval(timer); $('toHelp').setAttribute('aria-pressed', false); }
  function point() {
    end(); mode = 'ask'; player.pause(); document.body.classList.add('asking'); $('toHelp').setAttribute('aria-pressed', true);
    card.className = 'help card'; card.replaceChildren(make('b', '', 'What is this?'), make('p', '', `${coarse ? 'Tap' : 'Click'} anything, and it is explained. Nothing is changed.`), make('div', 'row', button('Done', end, 'main'))); card.hidden = false; hoop(null);
    put(card, $('screen').getBoundingClientRect()); const r = $('screen').getBoundingClientRect(); card.style.top = Math.max(8, r.top + (r.height - card.offsetHeight) / 2) + 'px';
  }
  function tell(e) {
    const a = about(document.elementFromPoint(e.clientX, e.clientY), e.clientX, e.clientY, line); if (!a) return;
    const row = make('div', 'row', button('Done', end, 'main')); if (a.press) row.append(button('Press it', () => { pressing = true; a.press.click(); pressing = false; if (mode === 'ask') { hoop(null); card.hidden = true; } }));
    card.replaceChildren(make('b', '', a.name), make('p', '', a.text || 'No more to say about this one.'), row); card.hidden = false; hoop(a.box); put(card, a.box);
  }
  card.addEventListener('click', (e) => { if (mode === 'ask' && !e.target.closest('button')) { card.hidden = true; hoop(null); } }); // out of the way of what lies under it
  const mine = (e) => e.target.closest && e.target.closest('.help');
  for (const n of ['pointerdown', 'pointermove', 'pointerup', 'pointercancel', 'mousedown', 'mouseup', 'click', 'dblclick', 'contextmenu', 'touchstart', 'touchend', 'dragstart']) addEventListener(n, (e) => {
    if (mode !== 'ask' || pressing || mine(e)) return;
    if (e.pointerType && n === 'pointerdown') from = [e.clientX, e.clientY]; if (n === 'pointerup' && from && Math.hypot(e.clientX - from[0], e.clientY - from[1]) < 10) tell(e);
    e.stopImmediatePropagation(); if (e.cancelable && (!n.startsWith('touch') || e.target.matches('input,select,textarea,canvas'))) e.preventDefault();
  }, { capture: true, passive: false });
  addEventListener('keydown', (e) => { if (!mode) return; if (e.key === 'Escape') { e.stopImmediatePropagation(); e.preventDefault(); end(); } else if (mode === 'ask' && !mine(e)) { e.stopImmediatePropagation(); if (e.key !== 'Tab') e.preventDefault(); } }, true);

  // ---------- the tour ----------
  let timer = 0, now = 0, kept = null, good = 0;
  const p = () => S.project, tabOf = (name) => [...$('tabs').children].find((b) => b.textContent.trim() === name), size = () => JSON.stringify([p().cuts, p().clips.map((c) => [c.in, c.gap])]), spot = (t, h = 0) => { const r = $('line').getBoundingClientRect(), x = Math.max(r.left + line.left + 20, Math.min(r.right - 30, r.left + line.x(t))); return new DOMRect(x - 16, r.top + line.cy + h, 32, line.ch - h); };
  const middle = (i) => (p().cuts[i] + (i ? p().cuts[i - 1] : 0)) / 2, sight = () => { const r = $('line').getBoundingClientRect(), t = line.t((line.left + line.w) / 2), i = p().cuts.findIndex((c) => c > t); return { i: Math.max(0, i), r }; };
  const border = () => { const m = line.t((line.left + line.w) / 2), all = p().cuts.map((_, i) => i).filter((i) => p().clips[i + 1] && !(p().clips[i + 1].gap > 1e-6)); return all.sort((a, b) => Math.abs(p().cuts[a] - m) - Math.abs(p().cuts[b] - m))[0] ?? 0; };
  const moved = () => JSON.stringify([p().look, p().clips.map((c) => c.look), p().over.map((o) => o.look)]);
  const STEPS = [
    { if: () => !p().clips.length, name: 'Something to play with', text: 'Press “Try with example material”: two small clips and a song. Or add your own.', at: () => (S.busy ? null : $('demo').getBoundingClientRect()), done: () => p().clips.length > 1 && !S.busy && !player.showing },
    { name: 'Play', text: 'The clips are cut to the song already: every cut is on a bar.', at: () => $('play').getBoundingClientRect(), done: () => player.playing, hold: 2500 },
    { name: 'Move in the song', text: coarse ? 'Drag the song or the clips sideways. Two fingers on it zoom in and out.' : 'Press or drag in the row of bar numbers. Ctrl and the wheel zoom, the wheel alone moves along.', at: () => { const r = $('line').getBoundingClientRect(); return coarse ? new DOMRect(r.left + 4, r.top + line.cy, r.width - 8, r.height - line.cy - 4) : new DOMRect(r.left + line.left, r.top, r.width - line.left - 4, 24); }, start: () => { player.pause(); return [player.time, line.zoom]; }, done: (k) => !player.playing && !line.drag && (Math.abs(player.time - k[0]) > 0.3 || Math.abs(line.zoom / k[1] - 1) > 0.1) },
    { name: 'Choose a clip', text: `${coarse ? 'Tap' : 'Click'} a clip. The tools are then for that clip alone.`, start: () => { player.pause(); }, at: () => spot(middle(sight().i)), done: () => q.chosen() === 'clip' && !line.drag },
    { name: 'Make it longer or shorter', text: 'Drag one of its white ends. It lands on the beat, and nothing of the footage is lost. With Ripple on (the chain), what follows moves along.', if: () => p().clips.length, start: size, at: () => { const i = Math.max(0, line.selected); return spot(p().cuts[i]); }, done: (k) => size() !== k && !line.drag },
    { name: 'Split', text: 'Move to the middle of a clip and press Split. While the song plays you can press it on the beat.', start: () => p().clips.length, at: () => (tabOf('Split') || $('tabs')).getBoundingClientRect(), done: (k) => p().clips.length > k },
    { name: 'Transitions', text: (coarse ? 'Tap' : 'Click') + ' the white line between two clips, and choose how one becomes the next.', if: () => p().clips.length > 1, start: () => { player.pause(); return JSON.stringify(p().trans.map((t) => t.type)); }, at: () => (q.chosen() === 'trans' && $('panel').querySelector('.tiles') && !$('panel').hidden ? $('panel').querySelector('.tiles') : null)?.getBoundingClientRect() || (q.chosen() === 'trans' && tabOf('Change') ? tabOf('Change').getBoundingClientRect() : spot(p().cuts[border()])), done: (k) => JSON.stringify(p().trans.map((t) => t.type)) !== k },
    { name: 'A filter on all of it', text: 'With nothing chosen, a filter covers the whole video. Open Filters and pick one. With a clip chosen, it is for that clip only.', start: () => { player.pause(); q.free(); return moved(); }, at: () => { const t = S.tab === 'Filters' && $('panel').querySelector('.tiles'); return (t || tabOf('Filters') || $('tabs')).getBoundingClientRect(); }, done: (k) => moved() !== k },
    { name: 'Let the music move it', text: 'Press ◇ beside a slider and choose what it follows: the bass, for example.', if: () => S.song && $('panel').querySelector('.mark'), start: moved, at: () => { const e = $('panel').querySelector('.over .seg[aria-label=Follows]') || $('panel').querySelector('.mark'); return e ? e.getBoundingClientRect() : tabOf('Filters') ? tabOf('Filters').getBoundingClientRect() : null; }, scroll: () => $('panel').querySelector('.over .seg[aria-label=Follows]') || $('panel').querySelector('.mark'), done: () => /"mod":\{"/.test(moved()) },
    { name: 'Changed your mind?', text: 'Undo takes back one thing at a time.', at: () => $('undo').getBoundingClientRect(), start: () => { good = 0; const f = () => { good = 1; }; $('undo').addEventListener('click', f, { once: true }); return 0; }, done: () => good === 1 },
    { name: 'The finished video', text: 'Render makes the file, to save or share. Your work is saved by itself as you go.', at: () => $('toRender').getBoundingClientRect(), done: () => S.tab === 'Render' },
    { name: 'That is the most of it', text: coarse ? 'For all the rest: press ? and then “What is this?”, and tap anything.' : 'Rest the mouse on anything to have it explained. The Keys button shows the keys.', last: true }
  ];
  function step(i) {
    while (STEPS[i] && STEPS[i].if && !STEPS[i].if()) i += 1; const s = STEPS[i]; now = i; if (!s) { end(); return; }
    kept = s.start ? s.start() : null; let won = 0;
    const row = make('div', 'row', make('small', 'grow', `${i + 1} of ${STEPS.length}`), ...(s.last ? [button('Done', end, 'main')] : [button('Stop', end), button('Next', () => step(i + 1))]));
    card.className = 'help card'; card.replaceChildren(make('b', '', s.name), make('p', '', s.text), row); card.hidden = false;
    const look = () => {
      if (mode !== 'tour') return; const r = s.at ? s.at() : null; hoop(won ? null : r); card.classList.toggle('won', !!won);
      const v = $('screen').getBoundingClientRect(); if (r) { put(card, r); free(card); } else { card.style.left = v.left + (v.width - card.offsetWidth) / 2 + 'px'; card.style.top = v.top + (v.height - card.offsetHeight) / 2 + 'px'; }
      if (!won && s.done && s.done(kept)) won = performance.now(); if (won && performance.now() - won > (s.hold || 900)) step(i + 1);
    };
    const e = s.scroll && s.scroll(); if (e) e.scrollIntoView({ block: 'nearest' }); clearInterval(timer); timer = setInterval(look, 150); look();
  }
  const tour = () => { end(); mode = 'tour'; $('toHelp').setAttribute('aria-pressed', true); step(0); };

  // ---------- the button ----------
  function ask() {
    if (mode) { end(); return; } if (!box.hidden) { box.hidden = true; return; } if (S.busy) return;
    const has = p().clips.length > 0, room = S.disk !== false, go = (f) => () => { box.hidden = true; f(); };
    const t = make('label', 'row'), c = document.createElement('input'); c.type = 'checkbox'; c.checked = tips; c.onchange = () => { tips = c.checked; try { localStorage.setItem('mv-tips', tips ? 'on' : 'off'); } catch { /* not allowed to remember */ } }; t.append(c, 'Explain what the mouse rests on');
    box.replaceChildren(button('What is this?', go(point), 'main'), make('p', '', `${coarse ? 'Tap' : 'Click'} anything to have it explained.`), button(has ? 'The tour, in a new project' : 'Take the tour', go(async () => { if (has && room) await q.newDoc(); tour(); }), has ? '' : 'main'), ...(has ? [button('The tour, in this project', go(tour))] : []), make('p', '', 'Ten small things to do, about two minutes.'), ...(coarse ? [] : [t]));
    if (has && !room) box.children[2].remove();
    box.hidden = false; const r = $('toHelp').getBoundingClientRect(); box.style.top = r.bottom + 6 + 'px'; box.style.left = Math.max(8, Math.min(innerWidth - box.offsetWidth - 8, r.right - box.offsetWidth)) + 'px';
  }
  $('toHelp').onclick = ask; $('showMe').onclick = () => { if (!S.busy) tour(); };
  addEventListener('pointerdown', (e) => { if (!box.hidden && !mine(e) && !e.target.closest('#toHelp')) box.hidden = true; }, true);
  addEventListener('keydown', (e) => { if (e.key === 'Escape' && !box.hidden) { box.hidden = true; e.stopImmediatePropagation(); } }, true);
  return { tour, point, end, get mode() { return mode; }, get step() { return now; }, of: (n, x, y) => about(n, x, y, line) };
}
