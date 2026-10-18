#include "Widgets.h"

namespace tl
{
namespace
{
    double nowSec() { return juce::Time::getMillisecondCounterHiRes() * 0.001; }
}

namespace px
{
    void notchedFrame4 (juce::Graphics& g, juce::Rectangle<int> r, juce::Colour c)
    {
        g.setColour (c);
        const int x = r.getX(), y = r.getY(), w = r.getWidth(), h = r.getHeight();
        g.fillRect (x + 4, y, w - 8, 4);
        g.fillRect (x + 4, y + h - 4, w - 8, 4);
        g.fillRect (x, y + 4, 4, h - 8);
        g.fillRect (x + w - 4, y + 4, 4, h - 8);
    }

    void dither (juce::Graphics& g, juce::Rectangle<int> r, juce::Colour c)
    {
        g.setColour (c);
        for (int yy = r.getY(); yy < r.getBottom(); yy += 4)
            for (int xx = r.getX() + (((yy - r.getY()) / 4) % 2) * 4; xx < r.getRight(); xx += 8)
                g.fillRect (xx, yy, juce::jmin (4, r.getRight() - xx), juce::jmin (4, r.getBottom() - yy));
    }
}

// ---------- кнопка ----------

PixelButton::PixelButton (Theme& t, const juce::String& l, const juce::String& tip, Style s)
    : juce::Button (l), theme (t), label (l), style (s)
{
    setWantsKeyboardFocus (false);
    setMouseClickGrabsKeyboardFocus (false);
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
    if (tip.isNotEmpty()) setTooltip (tip);
    if (s == Style::toggle) setClickingTogglesState (false);   // состояние ставит владелец
}

void PixelButton::paintButton (juce::Graphics& g, bool over, bool down)
{
    const auto& p = theme.palette();
    const bool live = isEnabled() && ! dimmed;
    const bool on = hot || style == Style::primary || (style == Style::toggle && getToggleState());
    auto r = getLocalBounds();
    auto face = down && live ? r.withTrimmedTop (4) : r.withTrimmedBottom (4);
    if (! (down && live))
        px::notched (g, r, 4, on ? p.brassLedge : p.wellLedge);
    px::notched (g, face, 4, on ? p.brass : onWell ? p.panel : p.well);
    if (! live)
        px::dither (g, face.reduced (4), on ? p.brassLedge : p.bg);   // недоступно: шахматка под надписью
    if (over && live)
        px::notchedFrame4 (g, face, on ? p.onBrass : p.brass);

    const auto ink = on ? p.onBrass : live ? p.ink : p.inkDim;
    if (icon != nullptr)
    {
        const int s = face.getHeight() >= 36 ? 3 : 2;
        const int iw = icon->w * s, ih = icon->h * s;
        if (label.isEmpty())
            px::bitmap (g, *icon, face.getCentreX() - iw / 2, face.getCentreY() - ih / 2, s, ink, flipIcon);
        else
        {
            auto in = face.reduced (12, 0);
            px::bitmap (g, *icon, in.getX(), face.getCentreY() - ih / 2, s, ink, flipIcon);
            px::label (g, label, in.withTrimmedLeft (iw + 8), 16.0f, ink, juce::Justification::centredLeft);
        }
    }
    else
        px::label (g, label, face, 16.0f, ink, juce::Justification::centred);
}

// ---------- внешний вид JUCE ----------

PixelLook::PixelLook (Theme& t) : theme (t) { refresh(); }

void PixelLook::refresh()
{
    const auto& p = theme.palette();
    setColour (juce::TextEditor::backgroundColourId, p.well);
    setColour (juce::TextEditor::textColourId, p.ink);
    setColour (juce::TextEditor::highlightColourId, p.brass);
    setColour (juce::TextEditor::highlightedTextColourId, p.onBrass);
    setColour (juce::TextEditor::outlineColourId, p.frame);
    setColour (juce::TextEditor::focusedOutlineColourId, p.brass);
    setColour (juce::CaretComponent::caretColourId, p.brass);
    setColour (juce::ScrollBar::thumbColourId, p.frame);
    setColour (juce::TooltipWindow::textColourId, p.ink);
}

void PixelLook::drawTooltip (juce::Graphics& g, const juce::String& text, int w, int h)
{
    const auto& p = theme.palette();
    juce::Rectangle<int> r (w, h);
    px::notched (g, r, 4, p.frame);
    px::notched (g, r.reduced (4), 4, p.panel);
    px::text (g, text, r.reduced (12, 4), 14.0f, p.ink, juce::Justification::centredLeft);
}

juce::Rectangle<int> PixelLook::getTooltipBounds (const juce::String& text, juce::Point<int> pos, juce::Rectangle<int> area)
{
    juce::GlyphArrangement ga;
    ga.addLineOfText (Theme::text (14.0f), text, 0.0f, 0.0f);
    const int w = ((int) std::ceil (ga.getBoundingBox (0, -1, true).getWidth()) + 24 + 3) / 4 * 4;
    const int h = 32;
    juce::Rectangle<int> r (pos.x + 12, pos.y + 20, w, h);
    if (r.getRight() > area.getRight()) r.setX (area.getRight() - w);
    if (r.getBottom() > area.getBottom()) r.setY (pos.y - h - 8);
    return r.constrainedWithin (area);
}

void PixelLook::fillTextEditorBackground (juce::Graphics& g, int w, int h, juce::TextEditor& ed)
{
    g.setColour (ed.findColour (juce::TextEditor::backgroundColourId));
    g.fillRect (0, 0, w, h);
}

void PixelLook::drawTextEditorOutline (juce::Graphics& g, int w, int h, juce::TextEditor& ed)
{
    const auto c = ed.hasKeyboardFocus (true) ? ed.findColour (juce::TextEditor::focusedOutlineColourId)
                                              : ed.findColour (juce::TextEditor::outlineColourId);
    g.setColour (c);
    g.fillRect (0, 0, w, 4);
    g.fillRect (0, h - 4, w, 4);
    g.fillRect (0, 0, 4, h);
    g.fillRect (w - 4, 0, 4, h);
}

void PixelLook::drawScrollbar (juce::Graphics& g, juce::ScrollBar&, int x, int y, int w, int h, bool vertical,
                               int thumbStart, int thumbSize, bool over, bool down)
{
    const auto& p = theme.palette();
    g.setColour (p.well);
    g.fillRect (x, y, w, h);
    g.setColour (over || down ? p.brass : p.frame);
    if (vertical) g.fillRect (x + 2, thumbStart, w - 4, thumbSize);
    else g.fillRect (thumbStart, y + 2, thumbSize, h - 4);
}

void styleTextField (juce::TextEditor& ed, const tokens::Palette& p, int maxChars)
{
    ed.setFont (Theme::text (16.0f));
    ed.setIndents (12, 8);
    ed.setInputRestrictions (maxChars);
    ed.setColour (juce::TextEditor::backgroundColourId, p.well);
    ed.setColour (juce::TextEditor::textColourId, p.ink);
    ed.setColour (juce::TextEditor::highlightColourId, p.brass);
    ed.setColour (juce::TextEditor::highlightedTextColourId, p.onBrass);
    ed.setColour (juce::TextEditor::outlineColourId, p.frame);
    ed.setColour (juce::TextEditor::focusedOutlineColourId, p.brass);
    ed.setColour (juce::CaretComponent::caretColourId, p.brass);
    ed.applyColourToAllText (p.ink);
    ed.setSelectAllWhenFocused (false);
}

// ---------- «точно?» ----------

ConfirmView::ConfirmView (Theme& t, const juce::String& q, const juce::String& okLabel, std::function<void()> onOk)
    : theme (t), question (q), ok (std::move (onOk)),
      yes (t, okLabel, txt ("Да — Enter"), PixelButton::Style::primary),
      no (t, txt ("Отмена"), txt ("Нет — Esc")),
      openedAt (nowSec())
{
    setWantsKeyboardFocus (false);
    addAndMakeVisible (yes);
    addAndMakeVisible (no);
    yes.onClick = [this] { accept(); };
    no.onClick = [this] { cancel(); };
    startTimerHz (10);
}

void ConfirmView::accept()
{
    auto f = ok;
    ok = nullptr;
    if (onClose) onClose();   // окно уходит; действие — после, чтобы оно не удаляло нас изнутри
    if (f) f();
}

void ConfirmView::cancel()
{
    ok = nullptr;
    if (onClose) onClose();
}

void ConfirmView::timerCallback()
{
    if (nowSec() - openedAt > 12.0)   // не ответили — значит, не надо
    {
        stopTimer();
        cancel();
        return;
    }
    repaint();
}

void ConfirmView::resized()
{
    auto r = getLocalBounds().reduced (24);
    auto row = r.removeFromBottom (44);
    no.setBounds (row.removeFromRight (160));
    row.removeFromRight (12);
    yes.setBounds (row.removeFromRight (juce::jmax (176, (yes.getButtonText().length() + 2) * 16 + 16)));
}

void ConfirmView::paint (juce::Graphics& g)
{
    const auto& p = theme.palette();
    auto r = getLocalBounds();
    px::notched (g, r, 8, p.brass);
    px::notched (g, r.reduced (4), 8, p.panel);
    auto in = r.reduced (24);
    px::label (g, txt ("Точно?"), in.removeFromTop (24), 16.0f, p.brass);
    in.removeFromTop (8);
    px::text (g, question, in.removeFromTop (56), 16.0f, p.ink, juce::Justification::topLeft, false, 2);
    auto hintRow = in.removeFromBottom (44);
    px::text (g, txt ("ENTER — ДА · ESC — НЕТ"), hintRow, 13.0f, p.inkDim, juce::Justification::centredLeft, true);
    // сколько осталось до «передумал»: восемь сегментов
    const double left = juce::jlimit (0.0, 1.0, 1.0 - (nowSec() - openedAt) / 12.0);
    const int on = (int) std::ceil (left * 8.0);
    for (int i = 0; i < 8; ++i)
    {
        g.setColour (i < on ? p.brass : p.brick);
        g.fillRect (r.getRight() - 24 - (8 - i) * 12 + 4, r.getY() + 24 + 4, 8, 8);
    }
}
} // namespace tl
