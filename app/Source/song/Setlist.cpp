#include "Setlist.h"

#include "ui/Theme.h"

namespace tl
{
namespace
{
    SongLayer layer (const char* name, fx::Kind kind, int octave = -2, bool triangle = true)
    {
        SongLayer l;
        l.name = txt (name);
        l.fx.kind = kind;
        l.fx.octave = octave;
        l.fx.triangle = triangle;
        return l;
    }

    Song song (const char* title, const char* key, double bpm, int bars, const char* form, std::initializer_list<SongLayer> layers)
    {
        Song s;
        s.title = txt (title);
        s.key = txt (key);
        s.bpm = bpm;
        s.bars = bars;
        s.form = txt (form);
        for (const auto& l : layers) s.layers.add (l);
        return s;
    }

    juce::String kindName (fx::Kind k)
    {
        return k == fx::Kind::bass ? "bass" : k == fx::Kind::pompe ? "pompe" : "none";
    }

    juce::var toVar (const Song& s)
    {
        auto* o = new juce::DynamicObject();
        o->setProperty ("title", s.title);
        o->setProperty ("key", s.key);
        o->setProperty ("bpm", s.bpm);
        o->setProperty ("beats", s.beats);
        o->setProperty ("bars", s.bars);
        o->setProperty ("form", s.form);
        juce::Array<juce::var> ls;
        for (const auto& l : s.layers)
        {
            auto* lo = new juce::DynamicObject();
            lo->setProperty ("name", l.name);
            lo->setProperty ("fx", kindName (l.fx.kind));
            if (l.fx.kind == fx::Kind::bass)
            {
                lo->setProperty ("octave", l.fx.octave);
                lo->setProperty ("voice", l.fx.triangle ? "triangle" : "shift");
            }
            if (l.fx.kind == fx::Kind::pompe)
            {
                lo->setProperty ("chop", l.fx.chop24 ? "24" : "all");
                lo->setProperty ("highpass", l.fx.highpassHz);
            }
            ls.add (juce::var (lo));
        }
        o->setProperty ("layers", ls);
        return juce::var (o);
    }

    Song fromVar (const juce::var& v)
    {
        Song s;
        s.title = v.getProperty ("title", txt ("Без названия")).toString();
        s.key = v.getProperty ("key", "").toString();
        s.form = v.getProperty ("form", "").toString();
        s.bpm = juce::jlimit (40.0, 320.0, (double) v.getProperty ("bpm", 180.0));
        s.beats = juce::jlimit (2, 7, (int) v.getProperty ("beats", 4));
        s.bars = juce::jlimit (1, 32, (int) v.getProperty ("bars", 8));
        if (auto* arr = v.getProperty ("layers", {}).getArray())
        {
            for (const auto& lv : *arr)
            {
                if (s.layers.size() >= Engine::kLayers) break;
                SongLayer l;
                l.name = lv.getProperty ("name", txt ("Слой")).toString();
                const auto k = lv.getProperty ("fx", "none").toString();
                l.fx.kind = k == "bass" ? fx::Kind::bass : k == "pompe" ? fx::Kind::pompe : fx::Kind::none;
                l.fx.octave = juce::jlimit (-2, -1, (int) lv.getProperty ("octave", -2));
                l.fx.triangle = lv.getProperty ("voice", "triangle").toString() != "shift";
                l.fx.chop24 = lv.getProperty ("chop", "24").toString() != "all";
                l.fx.highpassHz = (float) juce::jlimit (40.0, 600.0, (double) lv.getProperty ("highpass", 160.0));
                s.layers.add (l);
            }
        }
        if (s.layers.isEmpty())
            s.layers.add (layer ("Слой 1", fx::Kind::none));
        return s;
    }
}

SongConfig Song::config() const
{
    SongConfig c;
    c.bpm = bpm;
    c.bars = bars;
    c.beatsPerBar = beats;
    c.layers = juce::jlimit (1, Engine::kLayers, layers.size());
    for (int i = 0; i < c.layers; ++i) c.fx[(size_t) i] = layers[i].fx;
    return c;
}

juce::String Song::meta() const
{
    juce::String m;
    if (key.isNotEmpty()) m << key << txt (" · ");
    m << juce::roundToInt (bpm) << " bpm" << txt (" · ") << bars << txt (" тактов · ") << beats << "/4";
    if (form.isNotEmpty()) m << txt (" · ") << form;
    return m;
}

juce::Array<Song> Setlist::defaults()
{
    using fx::Kind;
    return {
        song ("Очи чёрные", "Am", 200, 8, "квадрат 8 тактов",
              { layer ("Бас", Kind::bass), layer ("Помпа", Kind::pompe) }),
        song ("Группа крови", "Am", 180, 8, "A 8 · B 8",
              { layer ("Бас", Kind::bass), layer ("Помпа", Kind::pompe), layer ("Подголосок", Kind::none) }),
        song ("Что такое осень", "Em", 140, 8, "A 8 · B 4",
              { layer ("Бас", Kind::bass, -1, false), layer ("Помпа", Kind::pompe) }),
        song ("Мохнатый шмель", "Dm", 220, 16, "A 16",
              { layer ("Бас", Kind::bass), layer ("Помпа", Kind::pompe) }),
        song ("Кукла колдуна", "Am", 160, 8, "A 8 · B 8",
              { layer ("Бас", Kind::bass), layer ("Помпа", Kind::pompe), layer ("Риф", Kind::none) }),
    };
}

Setlist::Setlist()
{
    path = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
               .getChildFile ("Application Support").getChildFile ("TREMOLOOP").getChildFile ("setlist.json");
    load();
}

void Setlist::load()
{
    error.clear();
    if (! path.existsAsFile())
    {
        list = defaults();
        save();
        return;
    }
    stamp = path.getLastModificationTime();
    juce::var root;
    const auto result = juce::JSON::parse (path.loadFileAsString(), root);
    juce::Array<Song> parsed;
    if (result.wasOk())
        if (auto* arr = root.getProperty ("songs", {}).getArray())
            for (const auto& v : *arr)
                parsed.add (fromVar (v));
    if (parsed.isEmpty())
    {
        error = result.wasOk() ? txt ("В setlist.json нет песен") : txt ("setlist.json не читается: ") + result.getErrorMessage();
        if (list.isEmpty()) list = defaults();
        return;
    }
    list = parsed;
}

void Setlist::save()
{
    auto* root = new juce::DynamicObject();
    root->setProperty ("version", 1);
    juce::Array<juce::var> arr;
    for (const auto& s : list) arr.add (toVar (s));
    root->setProperty ("songs", arr);
    path.getParentDirectory().createDirectory();
    path.replaceWithText (juce::JSON::toString (juce::var (root), false));
    stamp = path.getLastModificationTime();
}

int Setlist::add (const Song& s, int at)
{
    if (at < 0 || at > list.size()) at = list.size();
    list.insert (at, s);
    return at;
}

void Setlist::remove (int i)
{
    if (list.size() > 1 && i >= 0 && i < list.size())
        list.remove (i);
}

void Setlist::move (int from, int to)
{
    if (from >= 0 && from < list.size() && to >= 0 && to < list.size() && from != to)
        list.move (from, to);
}

Song Setlist::blank()
{
    return song ("Новая песня", "Am", 180, 8, "квадрат 8 тактов",
                 { layer ("Бас", fx::Kind::bass), layer ("Помпа", fx::Kind::pompe) });
}

bool Setlist::reloadIfChanged()
{
    if (! path.existsAsFile() || path.getLastModificationTime() == stamp)
        return false;
    load();
    return true;
}

juce::String accusative (const juce::String& name)
{
    auto s = lower (name);
    if (s.endsWith (txt ("а"))) return s.dropLastCharacters (1) + txt ("у");
    if (s.endsWith (txt ("я"))) return s.dropLastCharacters (1) + txt ("ю");
    return s;
}

juce::String describe (const fx::Params& p)
{
    if (p.kind == fx::Kind::bass)
        return (p.octave == -1 ? txt ("−1 октава") : txt ("−2 октавы")) + txt (" · ")
             + (p.triangle ? txt ("треугольник") : txt ("сдвиг"));
    if (p.kind == fx::Kind::pompe)
        return p.chop24 ? txt ("чоп на 2 и 4 · срез низа") : txt ("чоп на каждую долю · срез низа");
    return txt ("как сыграно");
}
} // namespace tl
