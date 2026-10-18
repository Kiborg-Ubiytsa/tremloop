#pragma once

#include <functional>
#include <memory>
#include <vector>

#include "song/Setlist.h"
#include "ui/Theme.h"
#include "ui/Widgets.h"

namespace tl
{
/**
    Редактор сет-листа и песен — экран поверх сцены, открывается на стопе (кнопка «Править», клавиша P).
    Слева песни: выбрать, добавить, копия, переставить, удалить. Справа песня: название, тональность, форма,
    темп, размер, такты и слои с обработкой. Всё сохраняется в setlist.json сразу, кнопки «Сохранить» нет.

    Здесь единственное место, где пробел печатает пробел: в текстовых полях. Кнопки фокус не берут.
*/
class EditorView final : public juce::Component, private juce::Timer
{
public:
    EditorView (Theme& theme, Setlist& setlist, int selected);
    ~EditorView() override;

    std::function<void (int selected)> onClose;                    // «Готово» или Esc
    std::function<void (int index, bool structural)> onChanged;    // песня поменялась; structural — список
    std::function<void()> onOpenFile;

    /** Сет-лист перечитан из файла снаружи — показать заново. */
    void refresh();
    int selected() const noexcept { return sel; }

    void paint (juce::Graphics& g) override;
    void resized() override;

private:
    class ListPane;
    class FormPane;

    void select (int index);
    /** Пересобрать форму после того, как кнопка внутри неё отработает: саму кнопку при этом удалим. */
    void rebuildSoon();
    void changed (bool structural);
    void timerCallback() override;

    Theme& theme;
    Setlist& list;
    int sel = 0;
    double deleteArmedAt = -1.0;

    PixelButton btnDone, btnFile, btnAdd, btnCopy, btnUp, btnDown, btnDelete;
    std::unique_ptr<ListPane> listPane;
    std::unique_ptr<FormPane> formPane;
    juce::Viewport listView, formView;
    juce::Rectangle<int> leftPanel, rightPanel, header;
};
} // namespace tl
