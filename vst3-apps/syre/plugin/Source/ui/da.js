/*  Syre in Danish: what the panel shows when its language is DANSK (shared/panel-lang.js says how a text is looked up).
    The page thinks in English and a host sees English; sound names, lane-set names and the eight drives' names stay English. */
"use strict";
window.PANEL_DA = (() => {
  //  the lanes: the name on the strip, the lane as a whole, and the lane inside a sentence
  const SPOR = { ACCENT: ["ACCENTSPOR", "ACCENT-sporet"], SLIDE: ["GLIDSPOR", "GLID-sporet"], OCTAVE: ["OKTAVSPOR", "OKTAV-sporet"], PLACE: ["PLADSSPOR", "PLADS-sporet"],
    DIRT: ["SNAVSSPOR", "SNAVS-sporet"], FILTER: ["FILTERSPOR", "FILTER-sporet"], DISTANCE: ["AFSTANDSSPOR", "AFSTAND-sporet"] };
  const LANE = "(ACCENT|SLIDE|OCTAVE|PLACE|DIRT|FILTER|DISTANCE)";

  //  the eight marker keys: name, what it does, the same in Danish
  const MARK = [
    ["ACCENT", "This note is accented.", "ACCENT", "Tonen får accent."],
    ["SLIDE", "This note is held into the next one, which glides.", "GLID", "Tonen holdes ind i den næste, som glider."],
    ["OCTAVE DOWN", "This note sounds an octave lower.", "OKTAV NED", "Tonen klinger en oktav lavere."],
    ["OCTAVE UP", "This note sounds an octave higher, up to C3; higher notes stay where they are.", "OKTAV OP", "Tonen klinger en oktav højere, op til C3; højere toner bliver, hvor de er."],
    ["RESTART LANES", "All lanes go back to their first step.", "SPOR FORFRA", "Alle spor går tilbage til deres første trin."],
    ["HOLD LANES", "While it is held the lanes stay on their step.", "HOLD SPOR", "Så længe den holdes, bliver sporene på deres trin."],
    ["CLEAN", "This note is plain: no lane, GRUDGE or battery touches it. DIRT ENGINE and FILTER stay.", "REN", "Tonen er rå: uden spor, NAG og batteri. SNAVSTYPE og FILTER gælder stadig."],
    ["REPLY NOW", "This note is answered, even with REPLY at zero or a note sounding.", "SVAR NU", "Tonen får svar, også når SVAR står på nul, eller en anden tone klinger."]
  ];
  const KEYS = ["C", "C#", "D", "D#", "E", "F", "F#", "G"];

  const words = {
    /* ---- the header ---- */
    "SYRE": "SYRE", "Syre": "Syre", "MORPH": "OMFORM", "CHOOSE SOUND": "VÆLG LYD", "UNDO": "FORTRYD", "REDO": "GENTAG", "HINTS": "TIPS", "SETTINGS": "INDSTILLINGER", "changed": "ændret",
    "THE SOUND BEFORE": "FORRIGE LYD", "Steps to the factory sound before this one. Undo brings the present one back as it was.": "Går til fabrikslyden før denne. FORTRYD henter den nuværende tilbage, som den var.",
    "THE NEXT SOUND": "NÆSTE LYD", "Steps to the next factory sound. Undo brings the present one back as it was.": "Går til den næste fabrikslyd. FORTRYD henter den nuværende tilbage, som den var.",
    "THE SOUND MORPH GOES TO": "DEN LYD, OMFORM GÅR TIL", "Opens the list: pick a factory sound or one of your own. The sound that is loaded stays. Nothing chosen: MORPH does nothing.": "Åbner listen: Vælg en fabrikslyd eller en af dine egne. Den lyd, der er hentet, bliver. Er intet valgt, gør OMFORM ingenting.",
    "SOUNDS AND LANE SETS": "LYDE OG SPORSÆT", "Click for the list: 62 sounds in six groups, eight lane sets, and your own. The arrows step through the sounds.": "Klik for at se listen: 62 lyde i seks grupper, otte sporsæt og dine egne. Pilene bladrer gennem lydene.",
    "DEMO RIFF": "DEMORIFF", "Plays a riff of sixteen notes so that a sound can be heard without a clip. It is never sent to the host.": "Spiller et riff på seksten toner, så en lyd kan høres uden et klip. Det sendes aldrig til musikprogrammet.",
    "Takes back the last move, lane edit or change of sound. Ctrl+Z.": "Tager den sidste bevægelse, sporændring eller skift af lyd tilbage. Ctrl+Z.", "Does it again. Ctrl+Y.": "Gør det igen. Ctrl+Y.",
    "These notes beside the controls, on or off.": "De her forklaringer ved knapperne, til eller fra.", "Hints, the size of the window, and which build this is. They are yours, not the sound's.": "Tips, vinduets størrelse, sprog og hvilken udgave det er. Indstillingerne er dine, ikke lydens.",

    /* ---- headings on the plate ---- */
    "THE PLAIN INSTRUMENT": "DET RÅ INSTRUMENT", "NOTE LANES": "NODESPOR", "THE FIVE EXTRAS": "DE FEM EKSTRA", "TONE AND PLAY": "KLANG OG SPIL",
    "AMOUNT": "MÆNGDE", "WILD": "VILD", "SEED": "FRØ",
    "Each note moves every lane one step on, each lane over its own length. Past half way, MORPH plays the other sound's lanes; its name stands here then.": "Hver tone flytter alle spor ét trin frem, hvert spor efter sin egen længde. Over halvvejs spiller OMFORM den anden lyds spor; så står dens navn her.",

    /* ---- the plain instrument: names and hints ---- */
    "WAVE": "BØLGE", "From the saw at 0 % to the square at 100 %; the square is made from the saw and changes shape with pitch.": "Fra savtak ved 0 % til firkant ved 100 %; firkanten er lavet af savtakken og skifter form med tonehøjden.",
    "TUNE": "STEMNING", "Tuning of the whole instrument in semitones. Shift moves it in tenths.": "Stemmer hele instrumentet i halvtoner. Med Shift går det i tiendedele.",
    "CUTOFF": "AFSKÆRING", "Where the filter rests, from dark to open.": "Hvor filteret hviler, fra mørkt til åbent.",
    "RESONANCE": "RESONANS", "How much the filter rings at its cutoff: the squelch.": "Hvor meget filteret ringer ved afskæringen: det er det, der svupper.",
    "ENV MOD": "KONTUR", "How far each note sweeps the filter open; at 0 % a little is left.": "Hvor langt hver tone åbner filteret; ved 0 % er der lidt tilbage.",
    "DECAY": "HENFALD", "How long the sweep of a normal note takes to fall; accented notes fall as ACCENT DECAY says. Acts from the next note.": "Hvor længe filteret er om at lukke igen på en almindelig tone; toner med accent følger ACCENTHENFALD. Virker fra næste tone.",
    "ACCENT": "ACCENT", "How much harder accented notes hit: louder, and with an extra push of the filter that builds up over accents in a row.": "Hvor meget hårdere toner med accent slår: kraftigere og med et ekstra skub til filteret, som vokser, når flere accenter følger efter hinanden.",
    "SUB": "SUB", "A clean tone one octave below, under everything.": "En ren tone en oktav under, nederst i det hele.",
    "BEYOND": "HINSIDES", "Takes the resonance past where the original stops, until the filter sings by itself.": "Fører resonansen længere ud, end originalen går, til filteret synger af sig selv.",
    "ACCENT DECAY": "ACCENTHENFALD", "How long the sweep of an accented note takes; 200 ms is the original's short one.": "Hvor længe filteret er om at lukke igen på en tone med accent; 200 ms er originalens korte tid.",
    "SLIDE TIME": "GLIDETID", "How fast a slide moves: two thirds of the way after this time, whatever the interval.": "Hvor hurtigt et glid går: to tredjedele af vejen efter så lang tid, uanset intervallet.",
    "SOFT START": "BLØD START", "How soft the start of each note is, from a hard click to a rounded start.": "Hvor blødt hver tone begynder, fra et hårdt klik til en rund start.",
    "NOTE LENGTH": "NODELÆNGDE", "AS PLAYED": "SOM SPILLET", "AS PLAYED follows the keys; the others cut every note to that part of a sixteenth at the song's tempo.": "SOM SPILLET følger tangenterne; de andre korter hver tone af til den del af en sekstendedel i sangens tempo.",
    "ACCENT FROM": "ACCENTGRÆNSE", "Notes played at least this hard are accented; 128 switches accents by velocity off.": "Toner, der er spillet mindst så hårdt, får accent; 128 slår accent efter kraft fra.",
    "SLIDE BY OVERLAP": "GLID VED OVERLAP", "ON: a note that starts while another is held slides to it. Needs NOTE LENGTH AS PLAYED; otherwise use the SLIDE key or lane.": "TIL: En tone, der begynder, mens en anden holdes, glider over fra den. Kræver NODELÆNGDE på SOM SPILLET; brug ellers GLID-tangenten eller GLID-sporet.",
    "BEND RANGE": "BØJNING", "How far the pitch wheel bends, in whole semitones.": "Hvor langt tonehjulet bøjer tonen, i hele halvtoner.",
    "VOLUME": "STYRKE", "The level of the whole instrument. At the very bottom it is OFF.": "Hele instrumentets niveau. Helt i bund er det FRA.",
    "PLAIN": "RÅ", "ON: lanes, drive, the other filters, placing and the five extras are all set aside, without losing their settings.": "TIL: Spor, drive, de andre filtre, placering og de fem ekstra er sat ud af spil, men beholder deres indstillinger.",
    "ON": "TIL", "OFF": "FRA",

    //  the short marks in the lanes
    "IB": "IB", "ID": "ID", "PC": "PC", "AB": "AB", "RW": "RW", "WF": "WF", "HD": "HD", "SN": "SN", "SY": "SY", "GR": "GR", "SC": "SC", "LA": "LA",

    /* ---- tone and play ---- */
    "DIRT": "SNAVS", "How hard the drive is pushed, from clean at 0 %. Needs a DIRT ENGINE, the DIRT lane or GRUDGE. The bass below 150 Hz never goes through it. Acts from the next note.": "Hvor hårdt drivet presses, fra rent ved 0 %. Kræver en SNAVSTYPE, SNAVS-sporet eller NAG. Bassen under 150 Hz går aldrig igennem det. Virker fra næste tone.",
    "DIRT ENGINE": "SNAVSTYPE", "NONE": "INGEN", "The drive every note gets unless the DIRT lane gives it another: eight kinds, from soft to destroyed.": "Det drive, hver tone får, medmindre SNAVS-sporet giver den et andet: otte slags, fra blødt til smadret.",
    "IDLE BURN": "IDLE BURN", "ION DRIVE": "ION DRIVE", "PLASMA COIL": "PLASMA COIL", "AFTERBURNER": "AFTERBURNER", "RAZOR WING": "RAZOR WING", "WARP FOLD": "WARP FOLD", "HYPERDRIVE": "HYPERDRIVE", "SUPERNOVA": "SUPERNOVA",
    "FILTER": "FILTER", "GROWL": "KNURREN", "SCREAM": "SKRIG", "LADDER": "STIGE", "The filter every note gets unless the FILTER lane gives it another. SYRE is the plain one.": "Det filter, hver tone får, medmindre FILTER-sporet giver den et andet. SYRE er det rå.",
    "ROOM": "RUM", "How much of a room there is around the placed notes; far notes take more of it. Needs the PLACE or DISTANCE lane.": "Hvor meget rum der er om de placerede toner; fjerne toner får mere af det. Kræver PLADS- eller AFSTAND-sporet.",
    "LISTENING ON": "LYT MED", "HEADPHONES": "HOVEDTELEFONER", "SPEAKERS": "HØJTTALERE", "HEADPHONES places notes around the head, behind included; SPEAKERS pans them, and behind is only duller.": "HOVEDTELEFONER placerer tonerne rundt om hovedet, også bagved; HØJTTALERE panorerer dem, og bagved er kun mattere.",
    "MORE": "MERE", "What is needed less often: slide time, soft start, accent decay, how notes are marked by playing, the bend range.": "Det, der sjældnere er brug for: glidetid, blød start, accenthenfald, hvordan spillet selv mærker tonerne, og bøjning.",
    "LEVEL": "NIVEAU", "What leaves the instrument, after VOLUME and before the rack. It turns red at the ceiling.": "Det, der kommer ud af instrumentet, efter STYRKE og før racket. Det bliver rødt ved loftet.",
    "ALL OFF": "SLUK ALT", "Stops every note, the demo riff and the replies, and lets go of the pedal and of the marker keys.": "Stopper alle toner, demoriffet og svarene og slipper pedalen og mærketangenterne.",
    "BWFX": "BWFX", "The shared effects rack, after the instrument.": "Det fælles effektrack, efter instrumentet.",
    "KEYS ?": "HJÆLP", "THE MARKER KEYS": "MÆRKETANGENTERNE", "How to mark notes from a clip.": "Sådan mærker du toner fra et klip.",
    "THE PLAIN INSTRUMENT, FURTHER": "MERE TIL DET RÅ INSTRUMENT", "PLAYING": "SPIL",

    /* ---- the lanes' two knobs, and RESTART ---- */
    "SLIDE": "GLID", "OCTAVE": "OKTAV", "PLACE": "PLADS", "DISTANCE": "AFSTAND",
    "How much the ACCENT lane does: how often its marked steps accent their note. At 0 % the lane is absent.": "Hvor meget ACCENT-sporet gør: hvor tit de markerede trin giver deres tone accent. Ved 0 % er sporet ude af spil.",
    "How much the SLIDE lane does: how often its marked steps slide into the next note. At 0 % the lane is absent.": "Hvor meget GLID-sporet gør: hvor tit de markerede trin glider ind i den næste tone. Ved 0 % er sporet ude af spil.",
    "How much the OCTAVE lane does: how often its steps move their note up or down by octaves; never above C3. At 0 % the lane is absent.": "Hvor meget OKTAV-sporet gør: hvor tit trinene flytter deres tone oktaver op eller ned; aldrig over C3. Ved 0 % er sporet ude af spil.",
    "How much the PLACE lane does: how far its steps move each note from the centre: left, right, in front, behind. At 0 % the lane is absent.": "Hvor meget PLADS-sporet gør: hvor langt trinene flytter hver tone fra midten: venstre, højre, foran, bagved. Ved 0 % er sporet ude af spil.",
    "How much the DIRT lane does: how much of its steps' own drive each note gets. At 0 % the lane is absent.": "Hvor meget SNAVS-sporet gør: hvor meget hver tone får af trinets eget drive. Ved 0 % er sporet ude af spil.",
    "How much the FILTER lane does: up to 40 % more and more steps take their own filter, from there all do; their cutoff and resonance offsets grow all the way. At 0 % the lane is absent.": "Hvor meget FILTER-sporet gør: Op til 40 % tager flere og flere trin deres eget filter, derfra gør alle det; deres forskydning af afskæring og resonans vokser hele vejen. Ved 0 % er sporet ude af spil.",
    "How much the DISTANCE lane does: how far its steps move each note between close, dry and clear, and far, muffled and in the room. At 0 % the lane is absent.": "Hvor meget AFSTAND-sporet gør: hvor langt trinene flytter hver tone mellem nær, tør og klar og fjern, dæmpet og ude i rummet. Ved 0 % er sporet ude af spil.",
    "RESTART": "FORFRA", "NEVER": "ALDRIG", "AFTER A PAUSE": "EFTER EN PAUSE", "1 BAR": "1 TAKT", "When the lanes go back to their first step: never, after a pause of a bar, or every so many bars of the song.": "Hvornår sporene går tilbage til deres første trin: aldrig, efter en takts pause eller for hver så mange takter af sangen.",

    /* ---- the five extras ---- */
    "CARRY": "OVERLØB", "Under a slide, the place, the drive and the filter glide to the next note too, not only the pitch.": "Under et glid glider også plads, drive og filter over til den næste tone, ikke kun tonehøjden.",
    "GRUDGE": "NAG", "Each pitch remembers how often it was hit and accented; the one you lean on gets angrier.": "Hver tonehøjde husker, hvor tit den er slået an og har fået accent; den, du bliver ved med at vende tilbage til, bliver mere vred.",
    "REPLY": "SVAR", "An echo of notes, not of sound: a second voice plays them again later, softer and further away.": "Et ekko af toner, ikke af lyd: En anden stemme spiller dem igen senere, svagere og længere væk.",
    "REPLY AFTER": "SVAR EFTER", "How long after a note its reply comes.": "Hvor længe efter en tone svaret kommer.",
    "REPLIES": "ANTAL SVAR", "How many times each note is answered.": "Hvor mange gange hver tone får svar.",
    "REPLY WHEN": "SVARER", "IN THE GAPS": "I PAUSERNE", "ALWAYS": "ALTID", "IN THE GAPS: a reply is left out when a played note is sounding.": "I PAUSERNE: Et svar bliver sprunget over, når en spillet tone klinger.",
    "BATTERY DRAIN": "FLADT BATTERI", "As the battery runs down it misremembers accents, octaves and lane steps, the same way each time.": "Når batteriet løber tør, husker det forkert på accenter, oktaver og trin i sporene, på samme måde hver gang.",
    "AFTERIMAGE": "GENFÆRD", "When a note begins, the last note's filter goes on ringing underneath for a moment.": "Når en tone begynder, ringer den forrige tones filter videre nedenunder et øjeblik.",
    "How far the sound has gone towards the one beside it: every knob glides there, choices change over on the way one by one, the lanes half way. At 0 % the loaded sound plays as it is.": "Hvor langt lyden er på vej mod den, der står ved siden af: Alle knapper glider derhen, valg skifter undervejs ét for ét, sporene halvvejs. Ved 0 % spiller den hentede lyd, som den er.",
    "REPLY: THE DETAILS": "SVAR: DETALJERNE", "REPLY  ·  THE DETAILS": "SVAR  ·  DETALJERNE", "How long after a note its reply comes, how many replies, and whether they wait for a gap.": "Hvor længe efter en tone svaret kommer, hvor mange svar der er, og om de venter på en pause.",

    /* ---- the strips: hints ---- */
    "Marked steps accent their note.": "Markerede trin giver deres tone accent.", "Marked steps slide into the next note.": "Markerede trin glider ind i den næste tone.", "Steps move their note up or down by octaves.": "Trinene flytter deres tone oktaver op eller ned.",
    "Each step is a direction round the head: left, right, in front, behind. With DISTANCE off it is the distance too.": "Hvert trin er en retning rundt om hovedet: venstre, højre, foran, bagved. Er AFSTAND slået fra, er det også afstanden.",
    "Each step may give its note another drive than the DIRT ENGINE, and how much.": "Hvert trin kan give sin tone et andet drive end det, SNAVSTYPE står på, og bestemme hvor meget.",
    "Each step may give its note another filter, with its own cutoff and resonance.": "Hvert trin kan give sin tone et andet filter med egen afskæring og resonans.",
    "Each step is how far away its note is: close, dry and clear, to far, muffled and in the room. The direction stays the PLACE lane's.": "Hvert trin er, hvor langt væk tonen er: fra nær, tør og klar til fjern, dæmpet og ude i rummet. Retningen bestemmer PLADS-sporet stadig.",
    "NEW SEED": "NYT FRØ", "LOCK THE SEED": "LÅS FRØET", "Keeps this lane's seed: the die leaves it alone, and so does a lane set that is loaded.": "Beholder sporets frø: Terningen lader det være, og det samme gør et sporsæt, du henter.", "LENGTH": "LÆNGDE",
    "That seed is locked": "Det frø er låst",

    /* ---- a lane opened large ---- */
    "CLOSE": "LUK", "Back to the panel. Esc does the same.": "Tilbage til panelet. Esc gør det samme.", "PLACE AND DISTANCE": "PLADS OG AFSTAND", "PATTERNS": "MØNSTRE",
    "PLACE  ·  the direction of each step": "PLADS  ·  hvert trins retning", "DISTANCE  ·  how far each step is": "AFSTAND  ·  hvor langt væk hvert trin er",
    "SLIDE INTO THE NEXT": "GLID TIL DEN NÆSTE", "2 OCTAVES UP": "2 OKTAVER OP", "1 UP": "1 OP", "1 DOWN": "1 NED", "2 DOWN": "2 NED", "AS DIRT ENGINE": "SOM SNAVSTYPE", "HOW MUCH": "HVOR MEGET", "AS FILTER": "SOM FILTER",
    "CUTOFF ± 1.2 OCT": "AFSKÆRING ± 1.2 OKT", "RESONANCE ±": "RESONANS ±", "DIRECTION": "RETNING", "CLOSE → FAR": "NÆR → FJERN",
    //  the floor plan
    "IN FRONT": "FORAN", "BEHIND": "BAGVED", "BEHIND: ONLY DULLER AND LOWER": "BAGVED: KUN MATTERE OG SVAGERE", "LEFT": "VENSTRE", "RIGHT": "HØJRE", "CLOSE BY": "NÆR", "FAR": "FJERN",
    "DISTANCE is on: PLACE gives the direction (drag a numbered dot round the rim), DISTANCE the radius. The small dots are every place that will occur.": "AFSTAND er slået til: PLADS giver retningen (træk en nummereret prik rundt langs kanten), AFSTAND giver radius. De små prikker er alle de pladser, der vil forekomme.",
    "Drag a numbered dot: direction and distance in one. Turn DISTANCE up and PLACE keeps the direction only.": "Træk i en nummereret prik: retning og afstand på én gang. Skru op for AFSTAND, så styrer PLADS kun retningen.",
    //  patterns
    "EVERY 2ND": "HVER 2.", "EVERY 3RD": "HVER 3.", "EVERY 4TH": "HVER 4.", "OFF BEATS": "EFTERSLAG", "AS IT CAME": "SOM FRA START", "PAIRS": "PAR", "3 AND 7": "3 OG 7",
    "DOWN EVERY 4TH": "NED HVER 4.", "UP EVERY 3RD": "OP HVER 3.", "DOWN, UP": "NED, OP", "STAIRS DOWN": "TRAPPE NED",
    "CIRCLE": "CIRKEL", "HALF CIRCLE IN FRONT": "HALVCIRKEL FORAN", "PING-PONG": "PINGPONG", "FRONT, BACK": "FORAN, BAGVED", "EVERY 3RD BEHIND": "HVER 3. BAGVED", "SPREAD": "SPREDT",
    "EVERY OTHER": "HVERANDEN", "ONE HARD HIT": "ÉT HÅRDT SLAG", "ALL EIGHT IN TURN": "ALLE OTTE PÅ SKIFT", "SOFT, HARD": "BLØDT, HÅRDT",
    "FOUR IN TURN": "FIRE PÅ SKIFT", "OPEN, CLOSED": "ÅBENT, LUKKET", "EVERY 3RD LADDER": "HVER 3. STIGE", "CLIMB": "OPAD",
    "WALKING AWAY": "FJERNER SIG", "COMING CLOSER": "NÆRMER SIG", "CLOSE ON THE BEAT": "NÆR PÅ SLAGET", "NEAR, FAR": "NÆR, FJERN", "RANDOM WALK": "TILFÆLDIG VANDRING",

    /* ---- the list of sounds and lane sets ---- */
    "SOUNDS": "LYDE", "MORPH GOES TO  ·  PICK A SOUND": "OMFORM GÅR TIL  ·  VÆLG EN LYD", "YOURS": "DINE", "LANE SETS": "SPORSÆT", "LANE SET": "SPORSÆT", "KEEP": "GEM", "DELETE": "SLET", "NO SOUND": "INGEN LYD",
    "A sound of your own.": "Din egen lyd.", "Your own sound.": "Din egen lyd.", "A lane set of your own.": "Dit eget sporsæt.", "a name": "et navn",
    "None yet. A sound of your own holds every setting and the lanes. They are kept in Documents\\Brokild patches\\Syre.": "Ingen endnu. Din egen lyd rummer alle indstillinger og sporene. Lydene ligger i Dokumenter\\Brokild patches\\Syre.",
    "SAVE SOUND": "GEM LYD", "Keeps every setting and the lanes as a sound of your own.": "Gemmer alle indstillinger og sporene som din egen lyd.",
    "SAVE LANE SET": "GEM SPORSÆT", "Keeps only the lanes: their steps, lengths, seeds, amounts and WILD, and RESTART. Loading one leaves the sound as it is.": "Gemmer kun sporene: deres trin, længder, frø, mængder og VILD samt FORFRA. Når du henter et sporsæt, forbliver lyden, som den er.",
    //  groups
    "DIRTY": "SNAVSEDE", "DEEP": "DYBE", "WANDERING": "VANDRENDE", "ANSWERING": "SVARENDE", "FALLING APART": "I OPLØSNING",

    /* ---- settings ---- */
    "HINTS BESIDE THE CONTROLS": "TIPS VED KNAPPERNE", "SHOWN": "VIST", "HIDDEN": "SKJULT", "SIZE OF THE WINDOW, PER CENT": "VINDUETS STØRRELSE, PROCENT", "LANGUAGE": "SPROG",
    "English or Danish. The names a host shows for automation stay English, and so do the sounds' names.": "Engelsk eller dansk. De navne, musikprogrammet viser til automation, forbliver engelske, og det gør lydenes navne også.",
    "Makes the window this large; everything keeps its proportions. The size is remembered.": "Gør vinduet så stort; alt beholder sine proportioner. Størrelsen bliver husket.",
    "MARKING NOTES FROM A CLIP": "MÆRK TONER FRA ET KLIP",

    /* ---- the menu of a control, and messages ---- */
    "CANCEL MIDI LEARN": "AFBRYD MIDI-LÆR", "MIDI LEARN": "MIDI-LÆR", "TYPE A VALUE": "SKRIV EN VÆRDI",
    "Choose the sound MORPH goes to first": "Vælg først den lyd, OMFORM skal gå til", "MORPH is at 100 %: this is heard when it goes down": "OMFORM står på 100 %: Det her høres først, når du skruer ned",
    "Give it a name first": "Skriv et navn først", "Give the sound a name first": "Giv først lyden et navn", "Give the lane set a name first": "Giv først sporsættet et navn",
    "That file is not a Syre sound": "Den fil er ikke en lyd til Syre", "That file is not a Syre lane set": "Den fil er ikke et sporsæt til Syre",
    "Moved to the Deleted folder": "Flyttet til mappen Deleted", "Moved to the Deleted folder. The sound itself is still here: SAVE SOUND keeps it again": "Flyttet til mappen Deleted. Selve lyden er her stadig: GEM LYD gemmer den igen", "Could not move the file": "Filen kunne ikke flyttes",
    "That step is no longer kept": "Det kan ikke fortrydes længere", "MIDI learn cancelled": "MIDI-lær er afbrudt",
    "the pedal": "pedalen", "the wheel": "hjulet", "bank select": "bankvalg", "kept for parameter numbers": "forbeholdt parameternumre", "a channel message": "en kanalbesked",

    /* ---- the sounds: PLAIN ---- */
    "The plain instrument: the saw, a medium squelch, nothing else switched on.": "Det rå instrument: savtak, middel svup, intet andet slået til.",
    "The square, darker and rounder, with a longer sweep. Still nothing but the seven knobs.": "Firkant, mørkere og rundere, og filteret lukker langsommere. Stadig kun de syv knapper.",
    "Tight and plucked: the saw, a quick sweep, every note cut to a quarter of a sixteenth.": "Stramt og knipset: savtak, et hurtigt filter, hver tone afkortet til en fjerdedel af en sekstendedel.",
    "Mellow and gliding: the square, nearly closed, soft starts and slow slides.": "Blødt og glidende: firkant, næsten lukket, bløde anslag og langsomme glid.",
    "The full squelch: high resonance, a deep sweep, accents that bite and build.": "Fuldt svup: høj resonans, et filter, der åbner langt, accenter, der bider og vokser.",
    "Long notes that run into each other, slow slides, and sweeps that take a second or two to fall, accents included.": "Lange toner, der løber ind i hinanden, langsomme glid og et filter, der er et sekund eller to om at lukke, også på accenterne.",
    "A rubber bass: the square kept dark over a strong clean sub, little squelch.": "En gummibas: firkant, holdt mørk over en kraftig ren sub, kun lidt svup.",
    "An octave up: a nasal lead line in short notes.": "En oktav op: en nasal melodilinje i korte toner.",
    "An octave down: slow, round and heavy, with soft starts.": "En oktav ned: langsom, rund og tung, med bløde anslag.",
    "BEYOND: the filter sings by itself, low, under each note. Nothing else but the plain instrument.": "HINSIDES: Filteret synger af sig selv, dybt, under hver tone. Ellers kun det rå instrument.",
    "No sweep at all: a bare, buzzing saw held open, long notes, no accents.": "Filteret står stille: en nøgen, snerrende savtak, holdt åben, lange toner, ingen accenter.",

    /* ---- DIRTY ---- */
    "The saw through ION DRIVE, and every third note bitten harder by the DIRT lane.": "Savtak gennem ION DRIVE, og SNAVS-sporet bider hårdere i hver tredje tone.",
    "The square, GROWL filter, AFTERBURNER and a sub. The note you lean on gets angrier (GRUDGE).": "Firkant, filteret KNURREN, AFTERBURNER og en sub. Den tone, du bliver ved med at vende tilbage til, bliver mere vred (NAG).",
    "Held and thick: a hollow wave pushed hard into IDLE BURN, long notes, hardly any sweep.": "Tykt og vedvarende: en hul bølge, presset hårdt ind i IDLE BURN, lange toner, et filter, der næsten ikke rører sig.",
    "Slurred: the LADDER filter into PLASMA COIL, soft starts, and every other note slides into the next.": "Sløret: filteret STIGE ind i PLASMA COIL, bløde anslag, og hveranden tone glider ind i den næste.",
    "Short and cutting: the SCREAM filter into RAZOR WING, hard accents, every note a quarter of a sixteenth.": "Kort og skærende: filteret SKRIG ind i RAZOR WING, hårde accenter, hver tone en fjerdedel af en sekstendedel.",
    "WARP FOLD on long sweeps: the tone folds over itself as the filter opens and closes.": "WARP FOLD på et langsomt filter: Tonen folder sig over sig selv, når filteret åbner og lukker.",
    "The GROWL filter into HYPERDRIVE with a sub beneath: bright teeth on a heavy body.": "Filteret KNURREN ind i HYPERDRIVE med en sub under: lyse tænder på en tung krop.",
    "SUPERNOVA: the square crushed into steps, dark and short, with a sub.": "SUPERNOVA: firkant, knust til trin, mørk og kort, med en sub.",
    "No drive of its own: the DIRT lane gives each note the next of the eight, soft to destroyed, and round again.": "Intet drive i sig selv: SNAVS-sporet giver hver tone det næste af de otte, fra blødt til smadret, og så forfra.",
    "ION DRIVE, with the DIRT lane half gone WILD and a GRUDGE: the notes you repeat get dirtier and angrier.": "ION DRIVE, med SNAVS-sporet halvt VILD og med NAG: De toner, du gentager, bliver mere snavsede og mere vrede.",
    "Slurred and smeared: ION DRIVE nearly full on long sweeps, with a slow slide into every fourth note.": "Sløret og udtværet: ION DRIVE næsten i top på et langsomt filter, med et langsomt glid ind i hver fjerde tone.",

    /* ---- DEEP ---- */
    "Low and round: the LADDER filter nearly closed over a clean sub, soft starts.": "Dyb og rund: filteret STIGE næsten lukket over en ren sub, bløde anslag.",
    "Short heavy notes: the square with IDLE BURN and a sub, every note cut to half a sixteenth.": "Korte, tunge toner: firkant med IDLE BURN og en sub, hver tone afkortet til en halv sekstendedel.",
    "An octave down through the GROWL filter over a full sub, soft and long.": "En oktav ned gennem filteret KNURREN over en fuld sub, blødt og langt.",
    "A short thud: the square shut almost completely over a sub, notes a quarter of a sixteenth long.": "Et kort bump: firkant, næsten helt lukket over en sub, toner på en fjerdedel af en sekstendedel.",
    "Long deep sweeps of the LADDER filter, with slow slides from the SLIDE lane.": "Filteret STIGE åbner langt og lukker langsomt, med langsomme glid fra GLID-sporet.",
    "Heavy blows: the square, the SCREAM filter kept low, PLASMA COIL and a sub; accents hit hard and ring a little longer.": "Tunge slag: firkant, filteret SKRIG holdt lavt, PLASMA COIL og en sub; accenterne slår hårdt og ringer lidt længere.",
    "Nearly a pure sub: the filter closed over the saw, the clean octave below at full.": "Næsten en ren sub: filteret lukket over savtakken, den rene oktav under for fuld styrke.",
    "Every third note drops an octave (the OCTAVE lane against the riff), with a sub under all of it.": "Hver tredje tone falder en oktav (OKTAV-sporet mod riffet), med en sub under det hele.",
    "Dub: a dark square with a sub, short notes, answered twice from further off in a room.": "Dub: en mørk firkant med en sub, korte toner, der får svar to gange længere ude i et rum.",
    "A low hum under long notes: the filter singing by itself at the bottom (BEYOND), a sub beneath.": "En dyb brummen under lange toner: Filteret synger af sig selv i bunden (HINSIDES), med en sub under.",
    "A fourth lower: the square through GROWL and a little WARP FOLD, over a sub.": "En kvart lavere: firkant gennem KNURREN og en smule WARP FOLD, over en sub.",

    /* ---- WANDERING ---- */
    "The notes walk round the head in eight directions while they come closer and go away in five steps: forty notes before a place repeats. Best on headphones.": "Tonerne går rundt om hovedet i otte retninger, mens de kommer nærmere og fjerner sig i fem trin: fyrre toner, før en plads går igen. Bedst i hovedtelefoner.",
    "Accents every seven notes, a filter change every five, a drive every three, and every fourth note far away: the riff never comes round the same.": "Accenter hver syvende tone, filterskift hver femte, drive hver tredje, og hver fjerde tone langt væk: Riffet kommer aldrig ens igen.",
    "All the way round in twelve steps, behind included, at one distance; slides carry the place along. Best on headphones.": "Hele vejen rundt i tolv trin, også bagved, i samme afstand; glidene tager pladsen med sig. Bedst i hovedtelefoner.",
    "Straight ahead, walking away: sixteen steps from close, dry and clear to far, muffled and in the room, then back at once.": "Lige frem og væk: seksten trin fra nær, tør og klar til fjern, dæmpet og ude i rummet, og så tilbage med det samme.",
    "Seven directions round the head against nine distances, in and out: sixty-three notes before a place comes again. Dark, with a sub.": "Syv retninger rundt om hovedet mod ni afstande, ind og ud: treogtres toner, før en plads går igen. Mørk, med en sub.",
    "Two short notes in front, left and right, and every third one from behind, darker and further off; a little IDLE BURN.": "To korte toner foran, til venstre og højre, og hver tredje bagfra, mørkere og længere væk; en smule IDLE BURN.",
    "Hard left, hard right, in short notes, while three distances pass underneath: near, middle, far.": "Helt til venstre, helt til højre, i korte toner, mens tre afstande skifter undervejs: nær, midt imellem, fjern.",
    "Five directions spread round the head against the four filters in turn: twenty notes before a door sounds the same.": "Fem retninger spredt rundt om hovedet mod de fire filtre på skift: tyve toner, før en dør lyder ens igen.",
    "A wandering line: octaves, slow slides that carry everything along, and a distance that walks at random, eleven steps long.": "En vandrende linje: oktaver, langsomme glid, der tager det hele med sig, og en afstand, der vandrer tilfældigt, elleve trin lang.",
    "A half circle in front, left to right in seven steps, with accents every five notes and a drive every three.": "En halvcirkel foran, fra venstre til højre i syv trin, med accent hver femte tone og drive hver tredje.",

    /* ---- ANSWERING ---- */
    "A second voice answers each note twice, three sixteenths later, softer and further away, in the gaps only. The played notes stay close and dry.": "En anden stemme svarer hver tone to gange, tre sekstendedele senere, svagere og længere væk, kun i pauserne. De spillede toner bliver nær og tørre.",
    "The square, called from the left and the right in turn and answered a quarter later whether there is room or not, with a short AFTERIMAGE under each new note.": "Firkant, der kalder skiftevis fra venstre og højre og får svar en fjerdedel senere, hvad enten der er plads eller ej, med et kort GENFÆRD under hver ny tone.",
    "Short stabs, each answered three times an eighth apart from further and further into a room.": "Korte stød, der hver får tre svar med en ottendedel imellem, længere og længere inde i et rum.",
    "Every note said twice, a sixteenth apart, whether there is room or not: a tight double.": "Hver tone sagt to gange med en sekstendedel imellem, hvad enten der er plads eller ej: en tæt dublering.",
    "Answered half a bar later, and the OCTAVE lane often puts the answer an octave below the call.": "Svaret kommer en halv takt senere, og OKTAV-sporet lægger det tit en oktav under kaldet.",
    "Dark and soft, far off in a large room, each note answered four times from behind and around.": "Mørkt og blødt, langt væk i et stort rum, og hver tone får fire svar bagfra og rundt omkring.",
    "Two answers a quarter apart, in the gaps, and each answer gets another drive than the call (the DIRT lane, five long).": "To svar med en fjerdedel imellem, i pauserne, og hvert svar får et andet drive end kaldet (SNAVS-sporet, fem trin langt).",
    "The whole line again a bar later, under the played one, through another filter now and then.": "Hele linjen igen en takt senere, under den spillede, af og til gennem et andet filter.",
    "Short notes through GROWL and IDLE BURN, an accent every third, each answered twice an eighth apart in the gaps.": "Korte toner gennem KNURREN og IDLE BURN, accent på hver tredje, og hver får to svar med en ottendedel imellem, i pauserne.",

    /* ---- FALLING APART ---- */
    "The battery half gone: accents and octaves are misremembered now and then, the same way each time round.": "Batteriet er halvt brugt: Det husker af og til forkert på accenter og oktaver, på samme måde hver gang.",
    "Nearly empty: steps are swapped and lost, drives and filters come as they please, and the notes drift off into the room. Still the same every time.": "Næsten tomt: Trin bliver byttet om og tabt, drive og filtre kommer, som de vil, og tonerne driver ud i rummet. Stadig ens hver gang.",
    "Only just going: a clean saw whose accents and octaves are misremembered once in a while.": "Kører kun lige akkurat: en ren savtak, hvor accenter og oktaver en gang imellem bliver husket forkert.",
    "The LADDER filter over a sub, the battery more than half gone, and a DIRT lane that chaos has got into.": "Filteret STIGE over en sub, batteriet mere end halvt brugt og et SNAVS-spor, der er gået kaos i.",
    "Empty: accents, octaves, lane steps and now the filter itself are misremembered. The same wreck every time.": "Tomt: Accenter, oktaver, trin i sporene og nu selve filteret bliver husket forkert. Det samme vrag hver gang.",
    "A full battery, but every lane half WILD: accents, octaves, places, drives and filters as the seeds will have it.": "Fuldt batteri, men hvert spor er halvt VILD: accenter, oktaver, pladser, drive og filtre, som frøene vil have det.",
    "GRUDGE at full on a line of accents: the note that is hit most turns dirty and screams, the others stay clean.": "NAG i top på en linje af accenter: Den tone, der bliver slået mest an, bliver snavset og skriger, de andre forbliver rene.",
    "Half a battery, answers a quarter later, and places that chaos moves about: nobody is where they should be.": "Et halvt batteri, svar en fjerdedel senere og pladser, som kaos flytter rundt på: Ingen er, hvor de burde være.",
    "Long sweeps with the last note's filter still ringing under each new one (AFTERIMAGE), and a battery a third gone.": "Et langsomt filter, hvor den forrige tones filter stadig ringer under hver ny (GENFÆRD), og et batteri, der er en tredjedel brugt.",
    "An octave down, short, nearly dead: SUPERNOVA breaks in on every fifth note, and the battery drops most of the marks.": "En oktav ned, kort, næsten død: SUPERNOVA bryder ind på hver femte tone, og batteriet taber de fleste mærker.",

    /* ---- the lane sets ---- */
    "The lanes as a new instance has them, all seven on: 16 accents, 7 slides, 5 octaves, 6 directions, 5 distances, 4 drives, 3 filters.": "Sporene, som de er, når Syre åbnes første gang, alle syv slået til: 16 accenter, 7 glid, 5 oktaver, 6 retninger, 5 afstande, 4 drive, 3 filtre.",
    "An accent every third note and a slide into every fourth. Nothing is moved.": "En accent hver tredje tone og et glid ind i hver fjerde. Intet bliver flyttet.",
    "Eight directions in a circle, front, right, behind, left, against three distances: twenty-four places. Headphones show it best.": "Otte retninger i en cirkel, foran, højre, bagved, venstre, mod tre afstande: fireogtyve pladser. Høres bedst i hovedtelefoner.",
    "Left, right, left, right, close; every fifth note from far in front.": "Venstre, højre, venstre, højre, tæt på; hver femte tone langt ude foran.",
    "Straight ahead: seven steps from close, dry and clear to far, muffled and in the room, then back at once. An accent on the nearest.": "Lige frem: syv trin fra nær, tør og klar til fjern, dæmpet og ude i rummet, og så tilbage med det samme. Accent på den nærmeste.",
    "The first of every four notes close and dry, the three between them far, from the left, behind and the right in turn.": "Den første af hver fire toner nær og tør, de tre imellem langt væk, skiftevis fra venstre, bagfra og fra højre.",
    "Six of the eight drives in turn with a clean note after each two, against the four filters, each a little differently open.": "Seks af de otte slags drive på skift med en ren tone efter hver to, mod de fire filtre, hvert lidt forskelligt åbent.",
    "All seven lanes with lengths that share little (11, 7, 9, 5, 3, 4, 13) and never restarting: thousands of notes before it all comes round.": "Alle syv spor med længder, der har lidt til fælles (11, 7, 9, 5, 3, 4, 13), og som aldrig går forfra: tusindvis af toner, før det hele gentager sig."
  };
  for (const [n, t, dn, dt] of MARK) { words[n] = dn; words[t] = dt; }

  const rules = [
    //  values
    [/^([+-]?[\d.]+) st$/, "$1 ht"], [/^[+-]?[\d.]+ (?:kHz|Hz|ms|dB)$/, "$&"], [/^(\d+) BARS$/, "$1 TAKTER"],
    //  the header, MORE and the demo riff
    [/^lanes: (.+)$/, "spor: $1"], [/^MORE(\s+\S)$/, "MERE$1"], [/^(\S\s+)DEMO RIFF$/, "$1DEMORIFF"], [/^Syre(\s+)·(\s+)build (.*)$/, "Syre$1·$2udgave $3"], [/^SIZE (.+)$/, "STØRRELSE $1"],
    //  the lanes
    [new RegExp("^" + LANE + " LANE$"), m => SPOR[m[1]][0]],
    [new RegExp("^" + LANE + " WILD$"), (m, tr) => tr(m[1]) + " VILD"],
    [new RegExp("^From the " + LANE + " lane as drawn at 0 % to fully chaotic at 100 %; the chaos is fixed by the lane's seed, so it repeats\\.$"), m => "Fra " + SPOR[m[1]][1] + ", som det er tegnet, ved 0 % til helt kaotisk ved 100 %; kaos ligger fast i sporets frø, så det gentager sig."],
    [new RegExp("^Draws a new seed for the " + LANE + " lane's chaos: what WILD does changes, and then repeats the same way\\. A locked seed is kept\\.$"), m => "Trækker et nyt frø til kaos i " + SPOR[m[1]][1] + ": Det, VILD gør, bliver et andet og gentager sig så på samme måde. Et låst frø bliver beholdt."],
    [new RegExp("^Drag to set how many steps the " + LANE + " lane has, 1 to 32\\. Lanes of different lengths drift against the riff and against each other\\.$"), m => "Træk for at bestemme, hvor mange trin " + SPOR[m[1]][1] + " har, 1 til 32. Spor med forskellig længde forskyder sig mod riffet og mod hinanden."],
    [/^(.+) The number is its length; the faint steps show it coming round again\. Click to open it large: draw the steps, pick a pattern, set the length\.$/, (m, tr) => tr(m[1]) + " Tallet er sporets længde; de svage trin viser, hvor det kommer igen. Klik for at åbne det stort: tegn trinene, vælg et mønster, sæt længden."],
    [/^(\d+) steps?, seed (\d+)\s+·\s+drag across the steps to draw\s+·\s+drag the brass bar to set the length\s+·\s+green steps are WILD's$/, "$1 trin, frø $2     ·     træk hen over trinene for at tegne     ·     træk i messingstangen for at sætte længden     ·     grønne trin kommer fra VILD"],
    //  the marker keys
    [/^(.+?)\s+·\s+key (\S+), MIDI note (\d+)$/, (m, tr) => tr(m[1]) + "  ·  tangent " + m[2] + ", MIDI-node " + m[3]],
    [/^(.+) In a clip: a note on this key under the note it marks, starting with it or just before it\. Here: click to hold it, click again to let go\.$/, (m, tr) => tr(m[1]) + " I et klip: en node på denne tangent under den node, den mærker, med start samtidig eller lige før. Her: Klik for at holde den, klik igen for at slippe."],
    //  the menu of a control, MIDI learn and the files
    [/^MIDI LEARN\s+\(now CC (\d+)\)$/, "MIDI-LÆR  (nu CC $1)"], [/^FORGET CC (\d+)$/, "GLEM CC $1"], [/^RESET TO (.+)$/, (m, tr) => "NULSTIL TIL " + tr(m[1])],
    [/^(.+) \(MIDI CC (\d+)\)$/, (m, tr) => tr(m[1]) + " (MIDI CC " + m[2] + ")"],
    [/^MIDI LEARN (.+): waiting - move a control on your controller$/, (m, tr) => "MIDI-LÆR " + tr(m[1]) + ": venter - drej på en knap på din controller"],
    [/^(.+) now follows CC (\d+)$/, (m, tr) => tr(m[1]) + " følger nu CC " + m[2]],
    [/^CC (\d+) \((.*)\) cannot be learnt: it is taken\. Move another control\.$/, (m, tr) => "CC " + m[1] + " (" + tr(m[2]) + ") kan ikke bruges: Den er optaget. Drej på en anden knap."],
    [/^Could not write (.+)$/, "Kunne ikke skrive $1"], [/^Saved the lane set (.+)$/, "Sporsættet $1 er gemt"], [/^Saved (.+)$/, "$1 er gemt"],
    //  TO <the sound MORPH goes to>
    [/^TO (.+)$/, "TIL $1"]
  ];

  /* ---- how to mark notes from a clip: the whole help text ---- */
  const enHelp = "The eight lowest keys make no sound: they mark the note that starts while they are held. In a clip, draw a short note on one of them under the note it is meant for, starting together with it or just before it."
    + MARK.map(([n, t], i) => KEYS[i] + "-2" + n + t).join("")
    + "Marker keys do not move the lanes. Notes can also be marked by playing: a note played at least as hard as ACCENT FROM is accented, and a note that starts while another is held slides to it (SLIDE BY OVERLAP); both are under MORE. "
    + "NOTE LENGTH cuts every note to a part of a sixteenth, so that a quickly drawn clip still sounds right; RESTART says when the lanes begin again."
    + "On this panel: click a marker key to hold it, click again to let go. Press low on a key of the keyboard for an accent; drag from key to key for a slide. The computer keys A W S E D F T G Y H U J K play (with Shift: accented), Z and X change the octave.";
  const daHelp = "De otte laveste tangenter giver ingen lyd: De <b>mærker</b> den tone, der begynder, mens de holdes. Tegn i et klip en kort node på en af dem <b>under den node, den gælder for</b>, med start samtidig eller lige før."
    + '<table style="margin:12px 0 10px 0;border-spacing:0 5px;font-size:13px">' + MARK.map(([, , n, t], i) => '<tr><td style="color:rgb(var(--k-value));width:52px">' + KEYS[i] + '-2</td><td style="width:150px;letter-spacing:.1em">' + n + '</td><td style="color:rgb(var(--k-soft))">' + t + "</td></tr>").join("") + "</table>"
    + "Mærketangenterne flytter ikke sporene. Toner kan også mærkes, når du spiller: Et anslag mindst så hårdt som <b>ACCENTGRÆNSE</b> giver accent, og en tone, der begynder, mens en anden holdes, glider over fra den (<b>GLID VED OVERLAP</b>); begge ligger under MERE. "
    + "<b>NODELÆNGDE</b> korter hver tone af til en del af en sekstendedel, så et hurtigt tegnet klip stadig lyder rigtigt; <b>FORFRA</b> bestemmer, hvornår sporene begynder igen.<div style=\"height:8px\"></div>"
    + "Her på panelet: Klik på en mærketangent for at holde den, klik igen for at slippe. Tryk nederst på en tangent for at få accent; træk fra tangent til tangent for at få et glid. Computerens taster A W S E D F T G Y H U J K spiller (med Shift: accent), Z og X skifter oktav.";

  return { words, rules, blocks: { [enHelp]: daHelp },
    //  what may be typed in a value, as the page understands it
    back: { "FRA": "OFF", "TIL": "ON", "ht": "st", "INGEN": "NONE", "KNURREN": "GROWL", "SKRIG": "SCREAM", "STIGE": "LADDER", "SOM SPILLET": "AS PLAYED", "ALDRIG": "NEVER", "EFTER EN PAUSE": "AFTER A PAUSE",
      "TAKTER": "BARS", "TAKT": "BAR", "I PAUSERNE": "IN THE GAPS", "ALTID": "ALWAYS", "HOVEDTELEFONER": "HEADPHONES", "HØJTTALERE": "SPEAKERS" },
    //  names of sounds and lane sets: in the header, in the list, in the strip below it, and where MORPH has taken the lanes over
    raw: "#snd .n, #laneWho, #chart .it[data-sound], #chart .it[data-user], #chart .it[data-set], #chart .it[data-userset], #chart .desc b" };
})();
