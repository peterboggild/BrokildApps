#pragma once
// KICKSTART in Danish. Only what the PANEL shows is translated: parameter ids,
// the names a host sees, saved patches and the engine never change.
// Words: GODAW/design/dansk/KICKSTART-ORDLISTE.md (the natural style, with the
// owner's own choices of 2026-12-31). This file is UTF-8 (built with /utf-8).
#include <JuceHeader.h>
#include <set>

namespace dansk
{
    inline bool on = false;                       // one language for every open panel
    inline std::set<juce::String> missing;        // asked for in Danish and not found (read by ksshot)

    inline juce::String u (const char* s) { return juce::String (juce::CharPointer_UTF8 (s)); }

    struct Knob { const char* id; const char* label; const char* hint; };
    inline const Knob knobs[] =
    {
        { "pitch",       "TONEHØJDE", "Tonen, som trommen falder til ro på. Nodens navn står over kurven." },
        { "sweep",       "TONEDROP",  "Hvor højt over TONEHØJDE slaget starter. Lidt på en 808, meget på en 909, endnu mere i gabber." },
        { "bend",        "BEND",      "Hvor hurtigt tonen falder. Kort er et smæld, langt er et zap." },
        { "decay",       "FORFALD",   "Tiden, til kroppen er faldet 60 dB." },
        { "curve",       "KURVE",     "0: dør jævnt ud som en rigtig tromme. 100: holdes fuldt og er så væk - den moderne sub." },
        { "wave",        "BØLGE",     "Fra sinus over trekant (909) til en afrundet firkant." },
        { "skin",        "SKIND",     "Fra elektronisk oscillator til et rigtigt trommeskind: skindets egne toner, og en tone der stiger, jo hårdere du slår." },
        { "click",       "KLIK",      "Køllens anslag." },
        { "tone",        "KLANG",     "Bump med filt, bank med træ, 909'erens støjklik, et digitalt tik." },
        { "grit",        "GRUS",      "Lavere samplerate og færre bit: 12-bit SP-12 og Linn 9000 omkring 30 %, 8-bit DMX omkring 55 %." },
        { "room",        "RUM",       "Luften omkring et rigtigt trommesæt. Send det ind i DRIVE, og det bliver til techno-rumlen." },
        { "attack",      "ATTACK",    "Mere eller mindre af de første få millisekunder." },
        { "sustain",     "SUSTAIN",   "Mere eller mindre af halen." },
        { "drive",       "DRIVE",     "Fire motorer fra Battlestar Overdrive, målt og stillet til samme lydstyrke." },
        { "engine",      "MOTOR",     "IDLE BURN er varmt rør, HYPERDRIVE er overtoner, KNIV er hård klipning, SUPERNOVA er knust." },
        { "colour",      "FARVE",     "Lavpasfilteret efter DRIVE. Helt åbent er intet filter." },
        { "comp",        "COMP",      "Threshold og ratio på én knap, som selv retter lydstyrken op." },
        { "speed",       "HURTIG",    "Langsom lader slaget slå igennem; hurtig trykker fladt og pumper." },
        { "level",       "NIVEAU",    "Lydstyrken ud. Et blødt loft holder alt under 0 dBFS." },
        { "velo",        "VELOCITY",  "Hvor meget et hårdt slag bliver kraftigere, lysere og falder længere i tone." },
        { "key",         "KEY TRACK", "Til: MIDI-noden bestemmer tonen, C1 = TONEHØJDE. Fra: alle noder spiller den samme stortromme." },
        { "snare",       "SNARE",     "Lilletrommen ved siden af: luften fra stortrommen får dens sejding til at rasle og skindene til at klinge. 0: ingen." },
        { "sntune",      "STEMNING",  "Lilletrommens dybeste tone; de andre ligger over den." },
        { "sndecay",     "FORFALD",   "Hvor længe lilletrommen bliver ved efter stortrommen (til 60 dB under)." },
        { "snmix",       "KLANG",     "0: kun sejdingens raslen. 100: kun skindenes klang." },
        { "ring",        "RING",      "En rigtig stortromme falder hurtigt, og så klinger skindene stille videre. Op: længere stille efterklang. 0: ét jævnt fald." },
        { "ringat",      "VED",       "Hvor langt trommen er faldet, når den stille efterklang tager over. Et hårdere slag når dertil senere." },
        { "second",      "2. TONE",   "To skind giver to toner: når de svinger sammen (TONEHØJDE, lang), og når de svinger mod hinanden (denne, højere og kortere). 0: én tone." },
        { "interval",    "INTERVAL",  "Hvor langt den anden tone ligger over TONEHØJDE." },
        { "seclen",      "LÆNGDE",    "Den anden tones længde i forhold til FORFALD (højst lige så lang)." },
        { "shell",       "KEDEL",     "Kedlen og forskindet klinger videre: en klynge dybe toner omkring TONEHØJDE, målt på en optaget stortromme. 0: ingen." },
        { "shelllen",    "LÆNGDE",    "Hvor længe kedlen klinger (til 60 dB under)." },
        { "roomcut",     "BUNDLØS",   "Hvad RUM hører. Op: kun køllen og lilletrommen, så luften kommer uden bulder. 0: det hele." },
        { "snap",        "SMÆLD",     "Hvor meget kraftigere og lysere køllen smælder ved et hårdt slag end ved et blødt. 0: som VELOCITY og KLANG siger." },
        { "burst",       "PUST",      "Skindet og luften i kedlen svarer køllen: støj, der svulmer op i få millisekunder og falder igen. 0: ingen." },
        { "burstat",     "TOP",       "Hvor lang tid pustet er om at nå sit højeste, efter at køllen rammer." },
        { "burstlen",    "LÆNGDE",    "Hvor lang tid pustet er om at falde fra toppen til 60 dB under." },
        { "burstbright", "LYS",       "Op: pustet mister sin dybe mellemtone og bliver til hvislen. Ned: et fyldigere bump af luft." },
        { "diffuse",     "DIFFUS",    "Tværer rummets ekkoer ud, så luften lyder som luft og ikke som en kam. 0: rummet, som det var." },
        { "punch",       "PUNCH",     "Hvor meget hårdere et hårdt slag rammer. Bløde slag bliver, som de er. 0: et hårdt slag er bare et kraftigere blødt." },
    };

    //  everything else on the panel, found by its English text
    struct Word { const char* en; const char* da; };
    inline const Word words[] =
    {
        { "BODY", "KROP" }, { "HIT", "SLAG" }, { "SPACE", "OMGIVELSER" }, { "KIT", "TROMMESÆT" }, { "ERA", "ÆRA" },
        { "RING & SHELL", "RING & KEDEL" }, { "TRANSIENT", "TRANSIENT" }, { "DRIVE", "DRIVE" }, { "COMP", "COMP" }, { "OUT", "UD" },
        { "ENGINE", "MOTOR" }, { "KEY TRACK", "KEY TRACK" },
        { "IDLE BURN", "IDLE BURN" }, { "HYPERDRIVE", "HYPERDRIVE" }, { "RAZOR WING", "KNIV" }, { "SUPERNOVA", "SUPERNOVA" },
        { "PITCH ", "TONEHØJDE " }, { "STARTS ", "STARTER " }, { "60 dB IN ", "60 dB PÅ " }, { "PITCH (Hz)", "TONEHØJDE (Hz)" },
        { "GR", "GR" }, { "HIT!", "SLÅ" }, { "click, space or MIDI", "klik, mellemrum eller MIDI" },
        { "SAVE", "GEM" }, { "LOAD", "HENT" }, { "SIMPLE", "ENKEL" }, { "ADVANCED", "AVANCERET" },
        { "Save kick", "Gem stortromme" }, { "Load kick", "Hent stortromme" },
        { "Save this kick as a patch in Documents\\Brokild patches\\Kickstart.", "Gemmer stortrommen i Dokumenter\\Brokild patches\\Kickstart." },
        { "Load a patch.", "Henter en gemt stortromme." },
        { "The controls a basic kick needs. The others keep their settings: switching the view never changes the sound.",
          "Det, en almindelig stortromme behøver. De andre knapper beholder deres indstillinger: lyden ændrer sig aldrig, når du skifter visning." },
        { "Every control.", "Alle knapper." },
        { "UNDO RESET", "FORTRYD" }, { "NO HIDDEN EDITS", "INGEN SKJULTE ÆNDRINGER" },
        { "Bring back the hidden controls as they were before the reset.", "Stiller de skjulte knapper, som de stod før." },
        { "Every control hidden in this view is as the sound was loaded.", "Alle skjulte knapper står, som da lyden blev hentet." },
        { "ACOUSTIC", "AKUSTISK" }, { "CLASSIC", "KLASSISK" }, { "MODERN", "MODERNE" }, { "FREDEDRUMS", "FREDEDRUMS" },
    };

    //  sounds with a Danish name on the panel; the others keep theirs
    inline const Word sounds[] = { { "Lo-Fi Dust", "Støv" } };

    inline juce::String tr (const char* en)
    {
        if (on)
        {
            for (const auto& w : words) if (std::strcmp (w.en, en) == 0) return u (w.da);
            missing.insert (en);
        }
        return en;
    }
    inline juce::String label (const char* id, const char* en)
    {
        if (on)
        {
            for (const auto& k : knobs) if (std::strcmp (k.id, id) == 0) return u (k.label);
            missing.insert (id);
        }
        return en;
    }
    inline juce::String hint (const char* id, const char* en)
    {
        if (on) for (const auto& k : knobs) if (std::strcmp (k.id, id) == 0) return u (k.hint);
        return en;
    }
    inline juce::String sound (const char* en)
    {
        if (on) for (const auto& w : sounds) if (std::strcmp (w.en, en) == 0) return u (w.da);
        return en;
    }
    //  Danish writes 52,0
    inline juce::String number (const juce::String& s) { return on ? s.replaceCharacter ('.', ',') : s; }
}
