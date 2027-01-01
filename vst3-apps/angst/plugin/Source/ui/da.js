/*  Angst in Danish (how it is looked up: shared/panel-lang.js).  The sounds' names stay as they are.
    HIT is SLAG and nothing else here is; ATTACK (the red button) is ANSLAG, in running text "knappen ANSLAG".  */
"use strict";
window.PANEL_DA = {
  raw: "#snd .n, #chart .s[tabindex]",                  // "none yet" in the list has no tabindex and is translated

  words: {
    /* ---- the eight, and the choices under them ---- */
    "HIT": "SLAG", "WEIGHT": "TYNGDE", "BITE": "BID", "DIRT": "SNAVS", "CUTOFF": "AFSKÆRING", "RESONANCE": "RESONANS", "LENGTH": "LÆNGDE", "MENACE": "ONDSKAB",
    "DRIVE KIND": "DRIVETYPE", "TUBE": "RØR", "CLIP": "KLIP", "FOLD": "FOLD", "RECTIFY": "ENSRET", "CRUSH": "KNUS", "AMP": "AMP",
    "FILTER": "FILTER", "LADDER": "STIGE", "SCREAM": "SKRIG", "COMB": "KAM", "THROAT": "SVÆLG",
    "MORPH": "OMFORM", "VOLUME": "STYRKE",

    /* ---- PANIC ATTACK ---- */
    "PANIC ATTACK": "PANIKANFALD", "FLINCH": "SPJÆT", "CHOKE": "KVÆL", "DISSOCIATE": "OPLØSNING", "TREMOR": "SKÆLVEN", "INTRUSIVE THOUGHT": "TVANGSTANKE", "TUNNEL": "TUNNEL",
    "SEIZURE": "KRAMPE", "BLACKOUT": "BLACKOUT", "ATTACK": "ANSLAG", "HOLD": "HOLD",

    /* ---- header, tabs, keys ---- */
    "SAVE": "GEM", "ALL OFF": "SLUK ALT", "BWFX": "BWFX", "UNDO": "FORTRYD", "REDO": "GENTAG", "CHOOSE SOUND": "VÆLG LYD", "changed": "ændret", "OUT": "UD",
    "KEYBOARD": "TANGENTER", "OSCILLATORS": "OSCILLATORER", "SHAPE": "FORM", "MOTION": "BEVÆGELSE", "END": "SLUT", "MORE": "MERE",
    "PITCH": "TONE", "MOD": "MOD", "GLIDE": "GLID", "OCTAVE": "OKTAV", "VELOCITY": "KRAFT", "BEND RANGE": "BØJNING",
    "MODE": "SPILLEMÅDE", "RETRIGGER": "GENSTART", "LEGATO": "LEGATO", "WHEEL": "HJUL", "VIBRATO": "VIBRATO",

    /* ---- the display ---- */
    "CORE": "KERNE", "UPPER": "TOP", "CEILING": "LOFT", "SILENT": "STILLE",

    /* ---- OSCILLATORS ---- */
    "CORE SHAPE": "KERNEFORM", "CORE OCTAVE": "KERNEOKTAV", "NOTE": "TONEN", "OCTAVE BELOW": "OKTAV UNDER",
    "WAVE": "BØLGE", "LEVEL": "NIVEAU", "FINE": "FIN", "BEAT": "TAKT", "KEY": "TANGENT",
    "SAW": "SAVTAK", "PULSE": "PULS", "VOX": "VOX", "SINE": "SINUS", "SQUARE": "FIRKANT", "TRIANGLE": "TREKANT", "NOISE": "STØJ", "METAL": "METAL",
    "UNISON": "UNISON", "UNISON DETUNE": "UNISON-FORSTEMNING", "DETUNE": "FORSTEMNING",
    "INTERVAL": "INTERVAL", "ROLE": "ROLLE", "MIX": "MIX", "FM": "FM", "RING": "RING", "SYNC": "SYNK",

    /* ---- SHAPE ---- */
    "LOUDNESS": "LYDSTYRKE", "ATTACK TIME": "ANSATS", "SUSTAIN": "SUSTAIN", "RELEASE": "SLIP",
    "SNAP": "SNERT", "SNAP TIME": "SNERTTID", "CRACK": "SMÆLD",
    "DRIVE": "DRIVE", "DRIVE PLACE": "DRIVE-PLADS", "PLACE": "PLADS", "BEFORE FILTER": "FØR FILTER", "AFTER FILTER": "EFTER FILTER", "BOTH": "BEGGE", "FEEDBACK": "FEEDBACK", "FB TONE": "FB-TONE",
    "FILTER ENVELOPE": "FILTERKONTUR", "ENV ATTACK": "KONTURANSATS", "ENV DECAY": "KONTURHENFALD", "ENV SUSTAIN": "KONTURSUSTAIN", "ENV CURVE": "KONTURKURVE", "DECAY": "HENFALD", "CURVE": "KURVE",
    "TO THE FILTER": "TIL FILTERET", "FILTER ENV": "FILTERKONTUR", "ENV": "KONTUR", "KEY FOLLOW": "FØLG TANGENT",
    "SECOND TARGET": "ANDET MÅL", "ENV TARGET": "KONTURMÅL", "ENV AMOUNT": "KONTURMÆNGDE", "TARGET": "MÅL", "AMOUNT": "MÆNGDE", "UPPER LEVEL": "TOPPENS NIVEAU",

    /* ---- MOTION ---- */
    "RATE": "HASTIGHED", "RANGE": "OMRÅDE", "SLOW": "LANGSOM", "FREE": "FRI", "1 BAR": "1 TAKT",
    "RAMP DOWN": "RAMPE NED", "RAMP UP": "RAMPE OP", "RANDOM": "TILFÆLDIG", "NO TARGET": "INTET MÅL", "AMOUNT 0": "MÆNGDE 0",

    /* ---- END ---- */
    "OUTPUT": "UDGANG", "WIDTH": "BREDDE", "GLUE": "LIM", "GLUE REDUCTION": "DÆMPNING FRA LIM", "CLIPPER": "KLIPPER",
    "ATTACK BUTTON": "KNAPPEN ANSLAG", "RISE": "STIGNING", "CALM": "RO", "CORE TOO": "MED KERNE",

    /* ---- values ---- */
    "ON": "TIL", "OFF": "FRA",

    /* ---- the list of sounds ---- */
    "HARD": "HÅRD", "GROWL": "KNURREN", "REESE": "REESE", "SUB": "SUB", "DREAD": "UHYGGE", "PANIC": "PANIK", "NERVE": "NERVE", "YOURS": "DINE", "none yet": "ingen endnu",
    "MORPH GOES TO:": "OMFORM GÅR TIL:", "NO SOUND": "INGEN LYD", "SAVE AS": "GEM SOM", "Name of your sound": "Lydens navn", "REPLACE": "ERSTAT", "DELETE": "SLET", "SURE?": "SIKKER?", "CLOSE": "LUK",
    "Your own sound.": "Din egen lyd.",
    "The file of this sound is not in your folder. What you hear is still here: SAVE keeps it.": "Lydens fil er ikke i din mappe. Det, du hører, er her stadig: GEM bevarer det.",
    "Its file was deleted. What you hear is still here: SAVE keeps it.": "Filen er slettet. Det, du hører, er her stadig: GEM bevarer det.",

    /* ---- the settings ---- */
    "SETTINGS": "INDSTILLINGER", "SKINS": "UDSEENDE", "SKIN": "UDSEENDE", "WINDOW": "VINDUE", "BLACK": "SORT", "RED": "RØD", "GREEN": "GRØN", "BONE": "KNOGLE", "STEEL": "STÅL",
    "TAKES PART": "ER MED", "WANDER": "VANDR", "SLOW CHANGE": "LANGSOMT", "CRACKS": "REVNER", "HINTS": "TIPS", "SIZE": "STØRRELSE", "LANGUAGE": "SPROG",
    "HOW OFTEN": "HVOR OFTE", "HOW LONG": "HVOR LÆNGE", "set-every": "Hvor ofte", "set-secs": "Hvor længe",

    /* ---- hints: the knobs ---- */
    "The front of the note: pitch snap, a push of level and a short crack of noise, with every note starting the same way.": "Tonens forkant: et snert i tonehøjden, et skub i niveauet og et kort smæld af støj. Hver tone starter ens.",
    "Level of the clean core under the sound; past the middle it also adds harmonics so small speakers hear the bass.": "Niveauet af den rene kerne under lyden. Over midten kommer der også overtoner til, så bassen kan høres i små højttalere.",
    "Upper mids: pushes the highs into the drive and lifts the 3 kHz range so the bass cuts through.": "Øvre mellemtone: skubber diskanten ind i forvrængningen og løfter området omkring 3 kHz, så bassen skærer igennem.",
    "How hard the upper path is driven; the loudness stays the same and the core stays clean.": "Hvor hårdt toppen bliver forvrænget. Lydstyrken er den samme, og kernen forbliver ren.",
    "Unease: slow beating, a dark formant, then a minor second and a tritone grinding under the note.": "Uro: langsomme svævninger, en mørk formant og til sidst en lille sekund og en tritonus, der gnaver under tonen.",
    "Where the filter sits; on COMB it is the pitch of the metal, on THROAT the vowel.": "Hvor filteret ligger. På KAM er det metallets tonehøjde, på SVÆLG vokalen.",
    "Emphasis at the cutoff; the low mids are kept. At the top LADDER and SCREAM sing by themselves, and COMB rings on.": "Fremhæver området ved afskæringen; den dybe mellemtone bevares. Helt oppe synger STIGE og SKRIG af sig selv, og KAM klinger videre.",
    "How long a note takes to fall to its SUSTAIN level; it also stretches RELEASE and ENV DECAY. With SUSTAIN at 100 % there is nothing to fall to, and only that stretch is left.": "Hvor længe en tone er om at falde til sit SUSTAIN-niveau. Den strækker også SLIP og filterkonturens HENFALD. Med SUSTAIN på 100 % er der intet at falde til, og så er det kun de to, den strækker.",
    "The core's wave, from a sine through a triangle to a rounded square.": "Kernens bølge: fra sinus over trekant til en afrundet firkant.",
    "Whether the core plays the note itself or the octave under it.": "Om kernen spiller selve tonen eller oktaven under.",
    "Reshapes A: adds the octave to the saw, narrows the pulse, folds the sine further, raises the vowel.": "Ændrer A's form: lægger oktaven til savtakken, gør pulsen smallere, folder sinussen mere, hæver vokalen.",
    "Reshapes B in the same way as A SHAPE.": "Ændrer B's form på samme måde som FORM for A.",
    "Fine tuning of B in cents; small values make A and B beat.": "Finstemmer B i cent. Små værdier får A og B til at svæve mod hinanden.",
    "KEY plays B as a pitch. A note value locks B's cycle to the host's bars instead: each edge is a click that strikes the filter and the drive on the grid. B PITCH then multiplies (+1..+7 = x2..x8) or divides the speed, B FINE shifts the click off the grid, B SHAPE goes from sharp to round; PULSE and VOX click twice a cycle.":
      "TANGENT spiller B som en tone. En nodeværdi låser i stedet B's svingninger til musikprogrammets takter: hver kant er et klik, der rammer filteret og forvrængningen præcis på gitteret. TONE for B ganger så hastigheden (+1..+7 = x2..x8) eller deler den, FIN skubber klikket væk fra gitteret, og FORM går fra skarp til rund. PULS og VOX klikker to gange pr. svingning.",
    "How many detuned copies of A and B play; the core is never doubled.": "Hvor mange forstemte kopier af A og B der spiller. Kernen bliver aldrig fordoblet.",
    "How far the unison copies are spread in pitch.": "Hvor langt unisonkopierne er spredt i tonehøjde.",
    "Stereo spread of the unison copies; the bass below the split stays in the middle and the mono sum stays whole.": "Hvor bredt unisonkopierne ligger i stereo. Bassen under delefrekvensen bliver i midten, og lyden er hel, når den lægges sammen til mono.",
    "MIX is heard as it is; FM bends the phase of A and B; RING multiplies them; SYNC restarts A at its pitch.": "MIX høres, som den er; FM bøjer fasen i A og B; RING ganger dem med den; SYNK genstarter A med dens tonehøjde.",
    "LADDER is thick, SCREAM howls into its own distortion, COMB rings like metal, THROAT speaks vowels.": "STIGE er tyk, SKRIG hyler ind i sin egen forvrængning, KAM klinger som metal, SVÆLG taler i vokaler.",
    "How far the envelope opens the filter on each note, or closes it when turned left.": "Hvor meget konturen åbner filteret på hver tone, eller lukker det, når du drejer til venstre.",
    "How much the filter moves up the keyboard with the notes.": "Hvor meget filteret følger med tonerne op ad tangenterne.",
    "TUBE is warm and uneven, CLIP is square and buzzy, FOLD is metallic, RECTIFY adds the octave, CRUSH is digital, AMP is a high-gain stack.": "RØR er varm og skæv, KLIP er firkantet og snerrende, FOLD er metallisk, ENSRET lægger oktaven til, KNUS er digital, AMP er en guitarforstærker med højt gain.",
    "Driving before the filter is tamed by it; after the filter the resonance is torn up too.": "Ligger forvrængningen før filteret, bliver den tæmmet af det. Efter filteret bliver resonansen også flået i stykker.",
    "Feeds the drive's output back into itself: first a tuned ring, then a howl that the note has to fight.": "Sender forvrængningen tilbage i sig selv: først en stemt klang, så et hyl, som tonen må kæmpe imod.",
    "Tunes the feedback from the note itself up to four octaves above; sweeping it makes the drive talk.": "Stemmer feedbacken fra selve tonen og op til fire oktaver over. Skru på den, mens du spiller, og forvrængningen begynder at tale.",
    "How far above the note the pitch starts when HIT is up.": "Hvor højt over tonen tonehøjden starter, når SLAG er skruet op.",
    "How quickly the pitch falls onto the note.": "Hvor hurtigt tonehøjden falder ned på tonen.",
    "Loudness of the short burst of noise at the very front, scaled by HIT.": "Hvor kraftigt det korte stød af støj helt i starten er. Det følger SLAG.",
    "How fast a note reaches full level.": "Hvor hurtigt en tone når fuldt niveau.",
    "The level a held note settles at after LENGTH.": "Det niveau, en holdt tone falder til ro på efter LÆNGDE.",
    "How long the note takes to die away after the key is let go. LENGTH stretches it: about a third of this at short LENGTHs, up to three times at long ones.": "Hvor længe tonen er om at dø ud, når tangenten er sluppet. LÆNGDE strækker tiden: ned til cirka en tredjedel, når LÆNGDE er kort, og op til det tredobbelte, når den er lang.",
    "How fast the filter envelope rises.": "Hvor hurtigt filterkonturen stiger.",
    "How fast the filter envelope falls back. LENGTH stretches it: about a third of this at short LENGTHs, up to three times at long ones.": "Hvor hurtigt filterkonturen falder igen. LÆNGDE strækker tiden: ned til cirka en tredjedel, når LÆNGDE er kort, og op til det tredobbelte, når den er lang.",
    "Where the filter envelope rests while the key is held.": "Hvor filterkonturen hviler, mens tangenten holdes nede.",
    "Shape of the fall: left is a straight line, right drops at once and creeps the rest.": "Faldets form: til venstre en ret linje, til højre et brat fald, der kryber det sidste stykke.",
    "A second thing the same envelope moves, besides the filter.": "Endnu en ting, som den samme kontur flytter ud over filteret.",
    "How far the envelope moves its second target.": "Hvor langt konturen flytter sit andet mål.",
    "RETRIGGER hits every note afresh; LEGATO glides between overlapping notes without a new front.": "GENSTART slår hver tone an på ny. LEGATO glider mellem toner, der overlapper, uden ny forkant.",
    "Time to slide from one note to the next; fully left is off.": "Hvor længe det tager at glide fra én tone til den næste. Helt til venstre er det slået fra.",
    "Moves the whole instrument in octaves.": "Flytter hele instrumentet i oktaver.",
    "How many semitones the pitch wheel reaches.": "Hvor mange halvtoner tonehjulet når.",
    "How much harder playing makes the note louder, brighter and its front sharper.": "Hvor meget kraftigere, lysere og skarpere i forkanten tonen bliver, når du spiller hårdere.",
    "What the modulation wheel does; on ATTACK it works like holding the ATTACK button part of the way.": "Det, modulationshjulet gør. På ANSLAG virker det, som når du holder knappen ANSLAG delvist nede.",
    "A compressor over core and upper together, so they move as one sound.": "En kompressor over kerne og top under ét, så de bevæger sig som én lyd.",
    "The sound's own level into the compressor and clipper; factory sounds are matched with it.": "Lydens eget niveau ind i kompressoren og klipperen. Fabrikslydene er gjort lige kraftige med den.",
    "Your output level, after the clipper; sounds never change it. All the way down is OFF.": "Dit udgangsniveau efter klipperen. Lydene ændrer det aldrig. Helt nede er FRA.",
    "Every note jerks: its pitch, filter and start jump by an amount that is the same each time the song plays.": "Hver tone spjætter: tonehøjde, filter og start springer, og springene er de samme, hver gang sangen spiller.",
    "A starved supply: the louder the sound, the more it gasps, sags and cuts out.": "En strømforsyning, der ikke kan følge med: jo kraftigere lyden er, jo mere gisper den, synker sammen og falder ud.",
    "A vocal filter that clenches shut as the note dies.": "Et stemmefilter, der snører sig sammen, når tonen dør ud.",
    "The upper sound drifts away from its own bass, in pitch and in time.": "Toppen driver væk fra sin egen bas, både i tonehøjde og i tid.",
    "A heartbeat that speeds up into a shudder the longer the note is held.": "Et hjerteslag, der bliver hurtigere og ender i en skælven, jo længere tonen holdes.",
    "Pieces of earlier notes break in, locked to the tempo.": "Stumper af tidligere toner bryder ind, låst til tempoet.",
    "The sound narrows and closes the longer you hold; the next note opens it again.": "Lyden bliver smallere og lukker sig, jo længere du holder. Den næste tone åbner den igen.",
    "Tiny slices freeze and stutter, locked to the tempo.": "Bittesmå skiver fryser og hakker, låst til tempoet.",
    "Sudden dropouts and tape-stop falls, locked to the tempo.": "Pludselige udfald og dyk som et bånd, der går i stå, låst til tempoet.",
    "Hold it: every PANIC knob moves towards its own ATTACK setting; let go and they calm down again.": "Hold den nede: alle knapperne under PANIKANFALD bevæger sig mod deres eget røde mærke. Slip, og de falder til ro igen.",
    "How long the attack takes to come on.": "Hvor længe anfaldet er om at komme.",
    "How long it takes to pass after the button is let go.": "Hvor længe det er om at gå over, når knappen er sluppet.",
    "Lets the PANIC knobs reach the core as well; off, the bass stays solid whatever happens above it.": "Lader også knapperne under PANIKANFALD nå kernen. På FRA står bassen fast, uanset hvad der sker over den.",
    "How far the sound has gone towards the one beside it: every knob glides there, choices change over on the way one by one. At 0 % the loaded sound plays as it is.": "Hvor langt lyden er kommet mod den, der står ved siden af. Alle knapper glider derhen, og valgene skifter undervejs, ét ad gangen. På 0 % spiller den indlæste lyd, som den er.",

    /* ---- hints: everything else ---- */
    "PREVIOUS SOUND": "FORRIGE LYD", "Loads the sound before this one.": "Henter lyden før denne.", "NEXT SOUND": "NÆSTE LYD", "Loads the sound after this one.": "Henter lyden efter denne.",
    "SOUNDS": "LYDE", "Opens the list of all sounds, the factory's and your own.": "Åbner listen over alle lyde, både fabrikkens og dine egne.",
    "Saves what you hear, with its effects, as a sound of your own.": "Gemmer det, du hører, med effekter, som din egen lyd.",
    "BROKILD WORLD FX": "BROKILD WORLD FX", "The effects rack after the instrument; it is saved with the sound.": "Effekterne efter instrumentet. De bliver gemt sammen med lyden.",
    "Stops every note and lets go of the pedal, the wheels and ATTACK.": "Stopper alle toner og slipper pedalen, hjulene og knappen ANSLAG.",
    "The loudest moment of the output, in dB below full scale. Red means the rack pushed it over.": "Det kraftigste øjeblik på udgangen i dB under fuldt udslag. Rødt betyder, at effekterne har skubbet den over.",
    "THE SOUND MORPH GOES TO": "LYDEN, OMFORM GÅR TIL", "Opens the list: pick a factory sound or one of your own. The sound that is loaded stays. Nothing chosen: MORPH does nothing.": "Åbner listen: vælg en fabrikslyd eller en af dine egne. Den indlæste lyd bliver, hvor den er. Er intet valgt, gør OMFORM ingenting.",
    "Takes back the last move, or the last change of sound. Ctrl+Z.": "Fortryder den sidste ændring eller det sidste skift af lyd. Ctrl+Z.", "Does it again. Ctrl+Y.": "Gør det igen. Ctrl+Y.",
    "Skins, how they change, hints and the size of the window. They are yours, not the sound's.": "Udseende og hvordan det skifter, tips og vinduets størrelse. Indstillingerne er dine, ikke lydens.",
    "How the panel looks and how it changes.": "Hvordan panelet ser ud, og hvordan det skifter.", "Hints and size.": "Tips og størrelse.",
    "Closes the settings. Escape does the same.": "Lukker indstillingerne. Det gør Escape også.",
    "Changes to this skin now, in the way it always arrives.": "Skifter til dette udseende nu, på den måde, det altid kommer frem på.", "Whether WANDER may choose this skin.": "Om VANDR må vælge dette udseende.",
    "Changes the skin by itself now and then, while the window is open. Off goes back to BLACK.": "Skifter selv udseende en gang imellem, mens vinduet er åbent. På FRA går det tilbage til SORT.", "Minutes from one change to the next.": "Minutter fra ét skift til det næste.",
    "On: a skin arrives slowly. Off: at once.": "TIL: et nyt udseende kommer langsomt frem. FRA: med det samme.", "How long a slow change takes.": "Hvor længe et langsomt skift varer.",
    "Long loud playing makes fine cracks in the plate. The next skin mends them; without WANDER they heal when it is quiet.": "Når du spiller kraftigt længe, kommer der fine revner i pladen. Næste udseende lapper dem; uden VANDR heler de, når der er stille.",
    "Everything off at once: BLACK, no wandering, no slow changes, no cracks.": "Alt slået fra på én gang: SORT, ingen vandring, ingen langsomme skift, ingen revner.",
    "English or Danish. The names a host shows for automation stay English, and so do the sounds' names.": "Engelsk eller dansk. De navne, musikprogrammet viser til automation, forbliver engelske, og det gør lydenes navne også.",
    "Turns these notes on or off.": "Slår disse tips til eller fra.", "Sets the size of the window.": "Bestemmer vinduets størrelse.",
    "THE SOUND": "LYDEN", "The solid line is the fundamental taken out of the sound. The threads around it are everything else: together when the sound is steady, apart when it tears. In silence it shows, still and faint, what the knobs would give for the last note.": "Den kraftige linje er grundtonen, taget ud af lyden. Trådene omkring den er alt det andet: samlede, når lyden er rolig, spredte, når den flosser. Når der er stille, viser den svagt og uden bevægelse, hvad knapperne ville give for den sidste tone.",
    "Click lower on a key to play harder. On the computer: A to L play, W E T Y U O are the black keys, Z and X change octave.": "Klik længere nede på en tangent for at spille hårdere. På computeren: A til L spiller, W E T Y U O er de sorte tangenter, Z og X skifter oktav.",
    "PITCH WHEEL": "TONEHJUL", "Bends the note; it springs back when you let go. BEND RANGE sets how far.": "Bøjer tonen og springer tilbage, når du slipper. BØJNING bestemmer hvor langt.",
    "MODULATION WHEEL": "MODULATIONSHJUL", "Does what is chosen under WHEEL.": "Gør det, der er valgt under HJUL.", "Shows the keys.": "Viser tangenterne.",
    "The core, A and B, the copies and the three auxiliaries.": "Kernen, A og B, kopierne og de tre hjælpeoscillatorer.", "Envelopes, the front of the note, and details of filter and drive.": "Konturer, tonens forkant og detaljer om filter og drive.",
    "The two LFOs.": "De to LFO'er.", "Controls that have no place of their own yet.": "Knapper, der endnu ikke har deres egen plads.", "Width, compressor and level, and how the ATTACK button comes and goes.": "Bredde, kompressor og niveau, og hvordan knappen ANSLAG kommer og går.",
    "OCTAVE DOWN": "OKTAV NED", "Moves the keys one octave down. Z does the same.": "Flytter tangenterne en oktav ned. Det gør Z også.", "OCTAVE UP": "OKTAV OP", "Moves the keys one octave up. X does the same.": "Flytter tangenterne en oktav op. Det gør X også.",

    /* ---- what a hint adds just now ---- */
    "No effect now: this LFO has no TARGET.": "Uden virkning nu: denne LFO har intet MÅL.",
    "No effect now: AMOUNT is 0.": "Uden virkning nu: MÆNGDE er 0.",
    "No effect now: no TARGET is chosen.": "Uden virkning nu: der er ikke valgt noget MÅL.",
    "No effect now: LEVEL is 0.": "Uden virkning nu: NIVEAU er 0.",
    "No effect now: there is only one voice.": "Uden virkning nu: der er kun én stemme.",
    "No effect now: FILTER ENV is 0.": "Uden virkning nu: FILTERKONTUR er 0.",
    "No effect now: HIT is 0.": "Uden virkning nu: SLAG er 0.",
    "No effect now: SNAP is 0.": "Uden virkning nu: SNERT er 0.",
    "No effect now: FEEDBACK is 0.": "Uden virkning nu: FEEDBACK er 0.",
    "SYNC is now on FREE, so that RANGE is heard": "SYNK står nu på FRI, så OMRÅDE kan høres",
    "AMOUNT is now 50 %": "MÆNGDE er nu 50 %",
    "No effect now: with ROLE on SYNC only the pitch of this oscillator counts.": "Uden virkning nu: når ROLLE står på SYNK, tæller kun denne oscillators tonehøjde.",
    "SUSTAIN is at 100 %: the note does not fall, so LENGTH now only stretches RELEASE and ENV DECAY.": "SUSTAIN står på 100 %: tonen falder ikke, så LÆNGDE strækker nu kun SLIP og filterkonturens HENFALD.",
    "B BEAT is on: this now sets the speed of the clicks, x2 to x8 upwards, /2 to /8 downwards.": "TAKT er slået til for B: her bestemmer du nu klikkenes hastighed, x2 til x8 opad, /2 til /8 nedad.",

    /* ---- notices, menus ---- */
    "Choose the sound MORPH goes to first": "Vælg først den lyd, OMFORM skal gå til", "MORPH is at 100 %: this is heard when it goes down": "OMFORM er på 100 %: høres først, når den skrues ned",
    "Back to the sound before": "Tilbage til lyden før", "Forward to the sound after": "Frem til lyden efter", "All notes off": "Alle toner er stoppet",
    "That file is not an Angst sound": "Filen er ikke en lyd til Angst", "Give the sound a name first": "Giv først lyden et navn", "Moved to the Deleted folder": "Flyttet til mappen Deleted", "Could not move the file": "Filen kunne ikke flyttes", "That step is no longer kept": "Det trin er ikke gemt længere",
    "MIDI learn": "MIDI-lær", "Stop MIDI learn": "Stop MIDI-lær", "Type a value": "Skriv en værdi", "MOVE A KNOB": "DREJ EN KNAP", "NOT THAT ONE": "IKKE DEN",
    "Bank select": "Bankvalg", "The mod wheel (CC 1)": "Modulationshjulet (CC 1)", "The pedal (CC 64)": "Pedalen (CC 64)", "The pitch wheel": "Tonehjulet", "Pressure": "Tryk",

    /* ---- the factory sounds ---- */
    //  HARD
    "The default: a hard, snapping bass with a tube growl behind it.": "Standardlyden: en hård, smældende bas med knurrende rør.",
    "Short, square and exact: sixteenth-note body-music bass.": "Kort, firkantet og præcis: EBM-bas i sekstendedele.",
    "A folded sine punched through a rectifier; thuds like machinery.": "En foldet sinus hamret gennem en ensretter; dunker maskinelt.",
    "Half kick, half bass: a huge pitch snap over a clean core.": "Halvt stortromme, halvt bas: et enormt snert over en ren kerne.",
    "Thin pulses through the screaming filter, clipped flat.": "Tynde pulser gennem det skrigende filter, klippet flade.",
    "Sustained saws into the amp stack, with a tuned howl.": "Udholdte savtakker ind i guitarforstærkeren, med et stemt hyl.",
    "A square core and octave pulses: marching, blunt.": "En firkantet kerne og pulser i oktaver: marcherende, brutal.",
    "One saw, a ringing ladder and a clipper after it; slides when notes overlap.": "Én savtak, en klingende STIGE, så en klipper; glider ved overlap.",
    "A folded pulse that pumps on every eighth and builds through the bar.": "En foldet puls, der pumper i ottendedele og vokser gennem takten.",
    "A metallic crack on the front, a short amp-driven body behind it.": "Et metallisk smæld forrest og en kort, forvrænget krop bagved.",
    //  GROWL
    "The vowel filter swept every quarter note, through the amp stack.": "Vokalfilteret svinger på hver fjerdedel, gennem guitarforstærkeren.",
    "The vowel falls on each note: the classic talking bass.": "Vokalen falder på hver tone: den klassiske talende bas.",
    "Phase-modulated growl that opens and shuts in triplets.": "Fasemoduleret growl, der åbner og lukker i trioler.",
    "Five detuned saws wobbling under a resonant ladder, rectified.": "Fem forstemte savtakker vugger under en resonant STIGE, ensrettet.",
    "Hard sync swept upward every beat.": "Hård synk, der kører opad på hver fjerdedel.",
    "A comb filter moving under the note: hollow and sick.": "Et kamfilter, der bevæger sig under tonen: hult og sygt.",
    "A vowel oscillator whose formant moves, with feedback that talks back.": "En vokaloscillator med vandrende formant og feedback, der svarer igen.",
    "The screaming filter jumping at random every sixteenth, crushed.": "Det skrigende filter springer tilfældigt på hver sekstendedel, knust.",
    "Mostly feedback: the drive howls and its pitch is swept.": "Mest feedback: forvrængningen hyler, og hylet glider i tonehøjde.",
    "Ring-modulated fold and vowel, spat out by the envelope.": "Ringmoduleret fold og vokal, spyttet ud af konturen.",
    //  REESE
    "The classic: detuned saws rolling over a clean sub.": "Klassikeren: forstemte savtakker, der ruller over en ren sub.",
    "A wide reese through the screaming filter, slowly turning.": "En bred reese gennem det skrigende filter, langsomt drejende.",
    "Seven voices wide, two octaves, through the amp stack.": "Syv stemmer bred, to oktaver, gennem guitarforstærkeren.",
    "A reese whose folding drive swells every half bar.": "En reese, hvor foldningen svulmer op hver halve takt.",
    "Dark detuned pulses with a minor second grinding underneath.": "Mørke, forstemte pulser med en gnavende lille sekund under.",
    "A reese with tuned feedback drifting through it.": "En reese, som en stemt feedback driver igennem.",
    //  SUB
    "A long, snapping sub with a little grit on top; glides when notes overlap.": "En lang, smældende sub med lidt grus ovenpå; glider ved overlap.",
    "A triangle core with a short clipped pulse: plain and heavy.": "En kerne af trekant med en kort, klippet puls: enkel og tung.",
    "A sub hit that arrives distorted and leaves clean.": "Et stød af sub, der kommer forvrænget og går rent.",
    "A square core an octave under the played note.": "En firkantet kerne en oktav under den spillede tone.",
    "The pitch dives for a fifth of a second onto a long sub.": "Tonehøjden dykker i en femtedel sekund ned på en lang sub.",
    "A sustained sub with the amp stack shuddering above it.": "En udholdt sub med guitarforstærkeren skælvende ovenover.",
    //  METAL
    "Doom: everything into two amp stages, held.": "Doom: alt ind i to forstærkertrin, holdt.",
    "A comb tuned to the note with a metal cluster on top.": "En KAM stemt til tonen med en klynge af metal på toppen.",
    "Struck: a ring-modulated crack into a ringing comb.": "Slået an: et ringmoduleret smæld ind i en klingende KAM.",
    "Palm-muted: a short, bright chug through the amp stack.": "Håndfladedæmpet: et kort, lyst hug gennem guitarforstærkeren.",
    "Ring modulation a fifth up: clanging, not quite in tune.": "Ringmodulation en kvint oppe: klirrende, ikke helt i stemning.",
    "Slow, rectified twice, with low feedback and a tritone inside.": "Langsom, ensrettet to gange, med dyb feedback og en tritonus i.",
    //  DREAD
    "A slow brass-like swell of five voices over a sub.": "Fem stemmer, der langsomt svulmer op som messing over en sub.",
    "A crushed vowel gated in sixteenths while the vowel drifts.": "En knust vokal, hakket op i sekstendedele, mens vokalen driver.",
    "A slow choir of formants with a tritone under it.": "Et langsomt kor af formanter med en tritonus under.",
    "The filter sings above the note and the pitch sways under it.": "Filteret synger over tonen, og tonehøjden svajer under det.",
    "A sub drone with full MENACE and a low howl of feedback.": "En drone i subben med fuld ONDSKAB og et dybt hyl af feedback.",
    "Digital: crushed pulses, noise, random steps.": "Digital: knuste pulser, støj, tilfældige trin.",
    "A slow fold that never sits still.": "En langsom foldning, der aldrig sidder stille.",
    "A struck low note that closes slowly: the drop in a trailer.": "En dyb tone slås an og lukker langsomt: droppet i en trailer.",
    //  PANIC
    "TREMOR on: a heartbeat that speeds up while you hold. ATTACK takes it all the way.": "SKÆLVEN: hjertet banker hurtigere, mens du holder. ANSLAG tager det hele vejen.",
    "CHOKE on: the amp gasps when the sound is loud.": "KVÆL: forstærkeren gisper, når lyden er kraftig.",
    "THROAT on: each note closes like a jaw.": "SVÆLG: hver tone lukker sig som en kæbe.",
    "DISSOCIATE on: the reese floats off its own bass.": "OPLØSNING: reesen svæver væk fra sin egen bas.",
    "INTRUSIVE THOUGHT on: earlier notes cut in on a short riff bass.": "TVANGSTANKE: tidligere toner bryder ind i en kort riffbas.",
    "TUNNEL on: a wide sound that narrows until the next note.": "TUNNEL: en bred lyd, der bliver smallere indtil næste tone.",
    "SEIZURE and FLINCH on: stutters and jerks.": "KRAMPE og SPJÆT: hakker og spjætter.",
    "BLACKOUT on: dropouts and tape stops.": "BLACKOUT: udfald og bånd, der går i stå.",
    "Almost calm until ATTACK is held; then all nine arrive over half a second.": "Næsten rolig, til du holder ANSLAG nede; så kommer alle ni på et halvt sekund.",
    //  NERVE
    "LFO 1 at three times the note chops the upper sound: ring modulation that stays in tune.": "LFO 1 hakker toppen op ved tre gange tonen: ringmodulation, der holder stemningen.",
    "The screaming filter shaken about 900 times a second.": "Det skrigende filter, rystet omkring 900 gange i sekundet.",
    "The pitch of A and B bent by a ramp at twice the note: hard, in-tune FM over a clean core.": "A og B bøjet af en rampe ved det dobbelte af tonen: hård FM i stemning over en ren kerne.",
    "The fold drive jerked at random several thousand times a second, and A's shape at 150.": "Foldningen får tilfældige ryk flere tusind gange i sekundet, og A's form 150 gange.",
    "A square LFO near 30 Hz slams the filter open and shut: a rattle, not a wobble.": "En firkantet LFO ved cirka 30 Hz smækker filteret op og i: en rallen, ikke en vuggen.",
    "B clicks on every sixteenth into a ringing ladder tuned by the key: the riff decides what rings.": "B klikker i sekstendedele ind i en klingende STIGE, stemt af tangenten: riffet bestemmer, hvad der klinger.",
    "B ticks in triplets, up and down, into a comb tuned to the note.": "B tikker i trioler, op og ned, ind i en KAM stemt til tonen.",
    "B fires four clicks an eighth into a vowel and a howling amp; bend it up and the clicks become a tone.": "B skyder fire klik pr. ottendedel ind i en vokal og en hylende forstærker; bøj op, og de bliver til en tone."
  },

  rules: [
    /* ---- values ---- */
    [/^([+-]?[\d.]+) oct$/, "$1 okt"], [/^([+-]?[\d.]+) st$/, "$1 ht"],
    [/^[+-]?[\d.]+ (dB|ms|Hz|kHz|ct)$/, "$&"], [/^\d+ min( \d+ s)?$/, "$&"], [/^CC \d+$/, "$&"],
    [/^[A-G]#?-?\d+   [\d.]+ Hz$/, "$&"],               // the note in the display
    [/^[\d-]+( K?HZ-\d+)? K?HZ$/, "$&"],                // the LFO's fast ranges
    [/^(\d) BARS$/, "$1 TAKTER"], [/^NOTE (x\d|\/2)$/, "TONEN $1"],

    /* ---- names made of two ---- */
    [/^(FLINCH|CHOKE|THROAT|DISSOCIATE|TREMOR|INTRUSIVE THOUGHT|TUNNEL|SEIZURE|BLACKOUT) ATTACK$/, (m, tr) => tr(m[1]) + " VED ANSLAG"],
    [/^([AB]|AUX \d|LFO \d) (WAVE|SHAPE|PITCH|LEVEL|BEAT|FINE|INTERVAL|ROLE|RATE|SYNC|TARGET|AMOUNT|RANGE)$/, (m, tr) => m[1] + " " + tr(m[2])],
    [/^OSCILLATOR [AB]$/, "$&"], [/^LFO [12]$/, "$&"], [/^AUX \d$/, "$&"], [/^AUXILIARY (\d)$/, "HJÆLPEOSCILLATOR $1"],
    [/^BWFX MACRO \d$/, "$&"],                          // as it stands on the rack

    /* ---- hints that are the same for two, three or nine ---- */
    [/^Oscillator ([AB]): saw, pulse, a folded sine or a vowel-like sync tone\.$/, "Oscillator $1: savtak, puls, en foldet sinus eller en vokalagtig synktone."],
    [/^Oscillator ([AB]) in semitones against the played note\.$/, "Oscillator $1 i halvtoner i forhold til den spillede tone."],
    [/^Loudness of oscillator ([AB]) going into the drive and the filter\.$/, "Hvor kraftig oscillator $1 er på vej ind i forvrængningen og filteret."],
    [/^What auxiliary oscillator (\d) plays: a sine, saw, square, pitched noise or a metallic cluster\. With ROLE on SYNC it is not heard: only its pitch counts\.$/, "Det, hjælpeoscillator $1 spiller: sinus, savtak, firkant, støj med tonehøjde eller en metallisk klynge. Når ROLLE står på SYNK, høres den ikke: så tæller kun dens tonehøjde."],
    [/^How many semitones above or below the played note auxiliary (\d) sits\.$/, "Hvor mange halvtoner hjælpeoscillator $1 ligger over eller under den spillede tone."],
    [/^How much auxiliary (\d) does in its role: loudness, FM depth, ring depth, or how far the sync tone is swept\.$/, "Hvor meget hjælpeoscillator $1 gør i sin rolle: lydstyrke, dybde for FM eller RING, eller hvor langt synktonen bevæger sig."],
    [/^Speed of (LFO \d) when SYNC is FREE: 0\.02 to 40 Hz on SLOW, or across the chosen fast RANGE\.$/, "Hastigheden af $1, når SYNK står på FRI: 0.02 til 40 Hz på LANGSOM, eller inden for det hurtige OMRÅDE, du har valgt."],
    [/^FREE uses the RATE knob; a note value locks (LFO \d) to the host's bars; NOTE runs it at a multiple of the played pitch, so what it adds stays in tune\.$/, "FRI bruger knappen HASTIGHED. En nodeværdi låser $1 til musikprogrammets takter. TONEN kører den ved et multiplum af den spillede tonehøjde, så det, den lægger til, holder stemningen."],
    [/^The curve (LFO \d) draws\.$/, "Den kurve, $1 tegner."], [/^What (LFO \d) moves\.$/, "Det, $1 flytter."], [/^How far (LFO \d) moves its target, up or down\.$/, "Hvor langt $1 flytter sit mål, op eller ned."],
    [/^SLOW is an ordinary LFO; the three fast stages run it at audio rate, restarted on each note: the target is torn, not swept\. On PITCH a fast LFO leaves the core alone; MENACE cannot follow one\.$/, "LANGSOM er en almindelig LFO. De tre hurtige trin kører den så hurtigt, at den selv kan høres, og starter den forfra på hver tone: målet bliver flænget i stedet for at svinge. På TONE lader en hurtig LFO kernen være; ONDSKAB kan ikke følge med."],
    [/^Where (.+) goes while the ATTACK button is held\.$/, (m, tr) => "Hvor " + tr(m[1]) + " går hen, mens du holder knappen ANSLAG nede."],
    [/^No effect now: SYNC is on (.+) and sets the speed\. Choose FREE to use this\.$/, (m, tr) => "Uden virkning nu: SYNK står på " + tr(m[1]) + " og bestemmer hastigheden. Vælg FRI for at bruge denne."],
    [/^(.+)  (MIDI controller .+)$/, (m, tr) => tr(m[1]) + "  " + tr(m[2])], [/^MIDI controller (\d+)$/, "MIDI-controller $1"],

    /* ---- notices, menus ---- */
    [/^TO (.+)$/, "TIL $1"],
    [/^Undone: (.+)$/, (m, tr) => "Fortrudt: " + tr(m[1])], [/^Redone: (.+)$/, (m, tr) => "Gentaget: " + tr(m[1])],
    [/^(.+) back to its default$/, (m, tr) => tr(m[1]) + " er tilbage på standard"], [/^That is not a value for (.+)$/, (m, tr) => "Det er ikke en værdi for " + tr(m[1])],
    [/^Keys from (.+)$/, "Tangenter fra $1"], [/^Saved (.+)$/, "Gemt: $1"], [/^Could not write (.+)$/, "Kunne ikke skrive $1"],
    [/^Move a knob on your controller for (.+)$/, (m, tr) => "Drej en knap på din controller til " + tr(m[1])],
    [/^(CC \d+) moves (.+), no longer (.+)$/, (m, tr) => m[1] + " styrer " + tr(m[2]) + ", ikke længere " + tr(m[3])], [/^(CC \d+) moves (.+)$/, (m, tr) => m[1] + " styrer " + tr(m[2])],
    [/^(.+) cannot be learnt\. Move another\.$/, (m, tr) => tr(m[1]) + " kan ikke læres. Brug en anden."],
    [/^Data entry \((CC \d+)\)$/, "Dataværdi ($1)"], [/^A parameter number \((CC \d+)\)$/, "Et parameternummer ($1)"],
    [/^Forget MIDI controller (\d+)$/, "Glem MIDI-controller $1"], [/^Back to this sound's (.+)$/, (m, tr) => "Tilbage til lydens " + tr(m[1])], [/^Default: (.+)$/, (m, tr) => "Standard: " + tr(m[1])]
  ],

  blocks: {},

  //  what may be typed in a value field
  back: { "FRA": "OFF", "TIL": "ON", "okt": "oct", "oktav": "oct", "oktaver": "oct", "ht": "st", "halvtoner": "st", "halvtone": "st", "sek": "s", "cent": "ct" }
};
