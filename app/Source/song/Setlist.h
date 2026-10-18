#pragma once

#include <juce_core/juce_core.h>

#include "audio/Engine.h"

namespace tl
{
/** Слой песни: как называется и чем обрабатывается после записи. */
struct SongLayer
{
    juce::String name;
    fx::Params fx;
};

/** Песня — пресет: темп, размер, длина квадрата, слои. Хранится в setlist.json. */
struct Song
{
    juce::String title, key, form;
    double bpm = 180.0;
    int beats = 4;
    int bars = 8;
    juce::Array<SongLayer> layers;

    SongConfig config() const;
    juce::String meta() const;          // «Am · 200 bpm · 8 тактов · 4/4»
};

/**
    Сет-лист: ~/Library/Application Support/TREMOLOOP/setlist.json.
    Правится в редакторе приложения (кнопка «Править») или руками в файле — приложение подхватывает изменения само.
*/
class Setlist
{
public:
    Setlist();

    const juce::Array<Song>& songs() const noexcept { return list; }
    int size() const noexcept { return list.size(); }
    const Song& operator[] (int i) const { return list.getReference (juce::jlimit (0, list.size() - 1, i)); }
    Song& edit (int i) { return list.getReference (juce::jlimit (0, list.size() - 1, i)); }

    /** Вставить песню на место at (или в конец). Возвращает её номер. */
    int add (const Song& s, int at = -1);
    /** Убрать песню; последнюю не убирает — без песен сет-листа нет. */
    void remove (int i);
    /** Переставить песню с места from на место to. */
    void move (int from, int to);
    /** Новая песня: темп 180, 8 тактов, бас и помпа. */
    static Song blank();

    void save();
    /** Перечитать, если файл менялся снаружи. true — перечитан. */
    bool reloadIfChanged();
    juce::File file() const { return path; }
    juce::String lastError() const { return error; }

    static juce::Array<Song> defaults();

private:
    void load();
    juce::File path;
    juce::Time stamp;
    juce::Array<Song> list;
    juce::String error;
};

/** Название слоя в винительном падеже, строчными: «Помпа» → «помпу», «Бас» → «бас». */
juce::String accusative (const juce::String& name);
/** Короткое описание обработки слоя для экрана. */
juce::String describe (const fx::Params& p);
} // namespace tl
