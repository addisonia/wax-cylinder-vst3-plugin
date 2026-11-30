#pragma once

#include "WaxDSP.h"
#include "BinaryData.h"
#include <juce_gui_basics/juce_gui_basics.h>
#include <cmath>
#include <functional>

// =============================================================================
// Shared Embedded Old Standard TT Font Helper
// =============================================================================
namespace WaxFont
{
    inline juce::Typeface::Ptr getTypeface()
    {
        static juce::Typeface::Ptr typeface = []() -> juce::Typeface::Ptr
        {
            if (BinaryData::namedResourceListSize > 0)
            {
                int dataSize = 0;
                if (const auto *data = BinaryData::getNamedResource(BinaryData::namedResourceList[0], dataSize))
                    if (dataSize > 0)
                        return juce::Typeface::createSystemTypefaceFor(data, static_cast<size_t>(dataSize));
            }
            return nullptr;
        }();
        return typeface;
    }

    inline juce::Font make(float height)
    {
        if (auto tf = getTypeface())
            return juce::Font(juce::FontOptions(tf).withHeight(height));

        return juce::Font(juce::FontOptions(height).withName("Old Standard TT"));
    }
}

// =============================================================================
// 1. Clickable 3D Wax Cylinder Era Icon
// =============================================================================
class CylinderIconButton : public juce::Component
{
public:
    explicit CylinderIconButton(int eraIndexIn)
        : eraIndex(eraIndexIn)
    {
        setMouseCursor(juce::MouseCursor::PointingHandCursor);
    }

    void setSelected(bool shouldBeSelected)
    {
        if (selected != shouldBeSelected)
        {
            selected = shouldBeSelected;
            repaint();
        }
    }

    std::function<void(int)> onSelect;

    void mouseEnter(const juce::MouseEvent &) override
    {
        hovered = true;
        repaint();
    }
    void mouseExit(const juce::MouseEvent &) override
    {
        hovered = false;
        repaint();
    }

    void mouseDown(const juce::MouseEvent &) override
    {
        if (onSelect)
            onSelect(eraIndex);
    }

    void paint(juce::Graphics &g) override
    {
        const auto &era = WaxDSP::getEraProfiles()[static_cast<size_t>(eraIndex)];
        const auto bounds = getLocalBounds().toFloat().reduced(4.0f);

        g.setColour(selected ? juce::Colour(0xff3a2415) : juce::Colour(0xff1c130e));
        g.fillRoundedRectangle(bounds, 8.0f);

        g.setColour(selected ? juce::Colour(0xffdfb058)
                             : (hovered ? juce::Colour(0xff8a6b3e) : juce::Colour(0xff3c2a1d)));
        g.drawRoundedRectangle(bounds, 8.0f, selected ? 2.2f : 1.2f);

        const float liftY = selected ? -4.0f : (hovered ? -3.0f : 0.0f);

        const float cylW = bounds.getWidth() * 0.56f;
        const float cylH = bounds.getHeight() * 0.56f;
        const float cylX = bounds.getCentreX() - cylW * 0.5f;
        const float cylY = bounds.getY() + 14.0f + liftY;

        g.setColour(juce::Colours::black.withAlpha(0.45f));
        g.fillEllipse(cylX + 3.0f, cylY + cylH - 5.0f, cylW, 12.0f);

        const juce::Colour baseCol(era.cylinderBodyHex);
        const juce::Colour hiCol(era.cylinderHighlightHex);

        juce::ColourGradient bodyGrad(
            baseCol.darker(0.45f), cylX, cylY,
            baseCol.darker(0.55f), cylX + cylW, cylY, false);
        bodyGrad.addColour(0.30, hiCol);
        bodyGrad.addColour(0.55, baseCol);
        bodyGrad.addColour(0.82, baseCol.darker(0.25f));

        juce::Path cylPath;
        cylPath.addRoundedRectangle(cylX, cylY, cylW, cylH, 5.0f);
        g.setGradientFill(bodyGrad);
        g.fillPath(cylPath);

        g.setColour(juce::Colours::black.withAlpha(0.18f));
        for (float gy = cylY + 12.0f; gy < cylY + cylH - 8.0f; gy += 3.5f)
            g.drawHorizontalLine(static_cast<int>(gy), cylX + 2.0f, cylX + cylW - 2.0f);

        g.setColour(hiCol.brighter(0.15f));
        g.fillEllipse(cylX, cylY - 5.0f, cylW, 11.0f);
        g.setColour(juce::Colour(0xffd8cbb4));
        g.fillEllipse(cylX + cylW * 0.22f, cylY - 3.0f, cylW * 0.56f, 7.0f);
        g.setColour(juce::Colour(0xff1a120d));
        g.fillEllipse(cylX + cylW * 0.34f, cylY - 1.5f, cylW * 0.32f, 4.0f);

        const auto labelRect = juce::Rectangle<float>(
            bounds.getX() + 6.0f, bounds.getBottom() - 28.0f, bounds.getWidth() - 12.0f, 22.0f);
        g.setColour(selected ? juce::Colour(0xffe8d6b3) : juce::Colour(0xff2b1e16));
        g.fillRoundedRectangle(labelRect, 4.0f);

        g.setColour(selected ? juce::Colour(0xff23140b) : juce::Colour(0xffd2be9c));
        g.setFont(WaxFont::make(12.0f));
        g.drawText(era.shortName, labelRect, juce::Justification::centred);
    }

private:
    int eraIndex = 0;
    bool selected = false;
    bool hovered = false;
};

// =============================================================================
// 2. Interactive Antique Brass "WAX METER" Gauge (CLEAN -> CHUNKY)
// =============================================================================
class BrassWaxMeter : public juce::Component
{
public:
    BrassWaxMeter()
    {
        setMouseCursor(juce::MouseCursor::UpDownResizeCursor);
    }

    void setWaxValue(float newPercent)
    {
        waxPercent = juce::jlimit(0.0f, 100.0f, newPercent);
        repaint();
    }

    void setLiveAudioLevel(float level01)
    {
        liveLevel = juce::jlimit(0.0f, 1.0f, level01);
        repaint();
    }

    std::function<void()> onGestureBegin;
    std::function<void(float)> onValueChanged;
    std::function<void()> onGestureEnd;

    void mouseDown(const juce::MouseEvent &e) override
    {
        dragStartY = e.position.y;
        dragStartValue = waxPercent;
        if (onGestureBegin)
            onGestureBegin();
    }

    void mouseDrag(const juce::MouseEvent &e) override
    {
        const float deltaY = dragStartY - e.position.y;
        const float sensitivity = e.mods.isShiftDown() ? 0.25f : 0.72f;
        const float nextVal = juce::jlimit(0.0f, 100.0f, dragStartValue + deltaY * sensitivity);
        waxPercent = nextVal;
        if (onValueChanged)
            onValueChanged(nextVal);
        repaint();
    }

    void mouseUp(const juce::MouseEvent &) override
    {
        if (onGestureEnd)
            onGestureEnd();
    }

    void mouseDoubleClick(const juce::MouseEvent &) override
    {
        if (onGestureBegin)
            onGestureBegin();
        waxPercent = 72.0f;
        if (onValueChanged)
            onValueChanged(waxPercent);
        if (onGestureEnd)
            onGestureEnd();
        repaint();
    }

    void mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &wheel) override
    {
        if (onGestureBegin)
            onGestureBegin();
        waxPercent = juce::jlimit(0.0f, 100.0f, waxPercent + wheel.deltaY * 18.0f);
        if (onValueChanged)
            onValueChanged(waxPercent);
        if (onGestureEnd)
            onGestureEnd();
        repaint();
    }

    void paint(juce::Graphics &g) override
    {
        const auto area = getLocalBounds().toFloat().reduced(4.0f);

        juce::ColourGradient bezelGrad(
            juce::Colour(0xffe8c77b), area.getTopLeft(),
            juce::Colour(0xff705121), area.getBottomRight(), false);
        g.setGradientFill(bezelGrad);
        g.fillRoundedRectangle(area, 14.0f);

        const auto face = area.reduced(6.0f);

        juce::ColourGradient parchment(
            juce::Colour(0xfff4e6c4), face.getCentreX(), face.getY(),
            juce::Colour(0xffd4bc8c), face.getCentreX(), face.getBottom(), false);
        g.setGradientFill(parchment);
        g.fillRoundedRectangle(face, 10.0f);

        g.setColour(juce::Colour(0xff4e3619));
        g.drawRoundedRectangle(face, 10.0f, 1.5f);

        const float cx = face.getCentreX();
        const float cy = face.getBottom() - 26.0f;
        const float radius = juce::jmin(face.getWidth() * 0.43f, face.getHeight() * 0.66f);
        const float startAngle = -juce::MathConstants<float>::pi * 0.36f;
        const float endAngle = juce::MathConstants<float>::pi * 0.36f;

        juce::Path trackArc;
        trackArc.addCentredArc(cx, cy, radius, radius, 0.0f, startAngle, endAngle, true);
        g.setColour(juce::Colour(0xff8c7349).withAlpha(0.45f));
        g.strokePath(trackArc, juce::PathStrokeType(7.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        const float norm = waxPercent / 100.0f;
        const float activeAngle = startAngle + norm * (endAngle - startAngle);
        juce::Path fillArc;
        fillArc.addCentredArc(cx, cy, radius, radius, 0.0f, startAngle, activeAngle, true);
        g.setColour(juce::Colour(0xffb84a18).interpolatedWith(juce::Colour(0xffd97b1e), 1.0f - norm));
        g.strokePath(fillArc, juce::PathStrokeType(7.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        for (int i = 0; i <= 10; ++i)
        {
            const float frac = static_cast<float>(i) / 10.0f;
            const float a = startAngle + frac * (endAngle - startAngle);
            const float rInner = radius - ((i % 2 == 0) ? 13.0f : 9.0f);
            const float rOuter = radius - 3.0f;
            const float sinA = std::sin(a);
            const float cosA = -std::cos(a);

            g.setColour(i >= 8 ? juce::Colour(0xff9c2419) : juce::Colour(0xff3a2613));
            g.drawLine(cx + sinA * rInner, cy + cosA * rInner,
                       cx + sinA * rOuter, cy + cosA * rOuter,
                       (i % 2 == 0) ? 1.8f : 1.0f);
        }

        g.setColour(juce::Colour(0xff382411));
        g.setFont(WaxFont::make(14.5f));
        g.drawText("WAX METER", face.withTrimmedTop(7.0f).withHeight(19.0f), juce::Justification::centred);

        g.setFont(WaxFont::make(11.0f));
        g.setColour(juce::Colour(0xff5c401e));
        g.drawText("CLEAN",
                   juce::Rectangle<float>(face.getX() + 10.0f, face.getBottom() - 48.0f, 52.0f, 15.0f),
                   juce::Justification::centredLeft);
        g.drawText("CHUNKY",
                   juce::Rectangle<float>(face.getRight() - 66.0f, face.getBottom() - 48.0f, 56.0f, 15.0f),
                   juce::Justification::centredRight);

        const float jitter = (liveLevel * 0.055f) * std::sin(static_cast<float>(juce::Time::getMillisecondCounterHiRes() * 0.045));
        const float needleAngle = juce::jlimit(startAngle - 0.04f, endAngle + 0.04f, activeAngle + jitter);
        const float nx = cx + std::sin(needleAngle) * (radius + 2.0f);
        const float ny = cy - std::cos(needleAngle) * (radius + 2.0f);

        g.setColour(juce::Colours::black.withAlpha(0.25f));
        g.drawLine(cx + 2.0f, cy + 2.0f, nx + 2.0f, ny + 2.0f, 2.5f);

        g.setColour(juce::Colour(0xff261b14));
        g.drawLine(cx, cy, nx, ny, 2.4f);

        g.setColour(juce::Colour(0xffc99a45));
        g.fillEllipse(cx - 8.0f, cy - 8.0f, 16.0f, 16.0f);
        g.setColour(juce::Colour(0xff4a3214));
        g.drawEllipse(cx - 8.0f, cy - 8.0f, 16.0f, 16.0f, 1.5f);

        g.setColour(juce::Colour(0xff2e1c0d));
        g.setFont(WaxFont::make(15.5f));
        g.drawText(juce::String(static_cast<int>(std::round(waxPercent))) + "%",
                   face.withTrimmedTop(face.getHeight() - 22.0f).withHeight(19.0f),
                   juce::Justification::centred);
    }

private:
    float waxPercent = 72.0f;
    float liveLevel = 0.0f;
    float dragStartY = 0.0f;
    float dragStartValue = 72.0f;
};

// =============================================================================
// 3. Interactive Edison Wax Cylinder Phonograph
//    - Tug Down -> Increases Wobble + Momentary Flywheel Drag
//    - Double-Click -> Resets Current Era Parameters to Realistic Defaults
//    - Reactive Visuals for ERA, WAX, HORN (Giant Max Scale), WEAR, MOLD & WOBBLE
// =============================================================================
class PhonographPlayerComponent : public juce::Component
{
public:
    PhonographPlayerComponent()
    {
        setMouseCursor(juce::MouseCursor::DraggingHandCursor);
    }

    void setEraIndex(int idx)
    {
        eraIndex = juce::jlimit(0, 3, idx);
        repaint();
    }
    void setWobblePercent(float pct)
    {
        wobblePercent = juce::jlimit(0.0f, 100.0f, pct);
        repaint();
    }
    void setWaxPercent(float pct) { waxPercent = juce::jlimit(0.0f, 100.0f, pct); }
    void setHornPercent(float pct) { hornPercent = juce::jlimit(0.0f, 100.0f, pct); }
    void setWearPercent(float pct) { wearPercent = juce::jlimit(0.0f, 100.0f, pct); }
    void setMoldPercent(float pct) { moldPercent = juce::jlimit(0.0f, 100.0f, pct); }

    bool isDraggingWobble() const noexcept { return dragging; }

    void setTelemetry(float level01, float mandrelPhaseRad)
    {
        liveLevel = level01;
        mandrelPhase = mandrelPhaseRad;
        repaint();
    }

    std::function<void()> onWobbleGestureBegin;
    std::function<void(float)> onWobbleChanged;
    std::function<void()> onWobbleGestureEnd;
    std::function<void(float)> onTugStressChanged;
    std::function<void()> onResetCurrentEra;

    void mouseEnter(const juce::MouseEvent &) override
    {
        hovered = true;
        repaint();
    }
    void mouseExit(const juce::MouseEvent &) override
    {
        hovered = false;
        repaint();
    }

    void mouseDown(const juce::MouseEvent &e) override
    {
        dragging = true;
        dragStartY = e.position.y;
        dragStartWobble = wobblePercent;
        extraTugOffsetPx = 0.0f;

        if (onWobbleGestureBegin)
            onWobbleGestureBegin();
        repaint();
    }

    void mouseDrag(const juce::MouseEvent &e) override
    {
        const float deltaY = e.position.y - dragStartY;
        const float nextWobble = juce::jlimit(0.0f, 100.0f, dragStartWobble + deltaY * 0.78f);
        wobblePercent = nextWobble;

        extraTugOffsetPx = juce::jlimit(-6.0f, 16.0f, deltaY * 0.16f);
        const float stress = juce::jlimit(0.0f, 1.0f, deltaY / 85.0f);

        if (onWobbleChanged)
            onWobbleChanged(nextWobble);
        if (onTugStressChanged)
            onTugStressChanged(stress);

        repaint();
    }

    void mouseUp(const juce::MouseEvent &) override
    {
        dragging = false;
        extraTugOffsetPx = 0.0f;

        if (onTugStressChanged)
            onTugStressChanged(0.0f);
        if (onWobbleGestureEnd)
            onWobbleGestureEnd();

        repaint();
    }

    void mouseDoubleClick(const juce::MouseEvent &) override
    {
        dragging = false;
        extraTugOffsetPx = 0.0f;

        if (onResetCurrentEra)
            onResetCurrentEra();

        repaint();
    }

    void paint(juce::Graphics &g) override
    {
        const auto area = getLocalBounds().toFloat().reduced(6.0f);
        const auto &era = WaxDSP::getEraProfiles()[static_cast<size_t>(eraIndex)];

        const float waxNorm = waxPercent / 100.0f;
        const float hornNorm = hornPercent / 100.0f;
        const float wearNorm = wearPercent / 100.0f;
        const float moldNorm = moldPercent / 100.0f;
        const float wobbleNorm = wobblePercent / 100.0f;

        juce::ColourGradient chamberGrad(
            juce::Colour(0xff231710), area.getCentreX(), area.getY(),
            juce::Colour(0xff120b07), area.getCentreX(), area.getBottom(), false);
        g.setGradientFill(chamberGrad);
        g.fillRoundedRectangle(area, 12.0f);

        // Keep giant max-range horn & sound arcs neatly clipped inside the showcase frame
        g.saveState();
        juce::Path chamberClip;
        chamberClip.addRoundedRectangle(area.reduced(1.5f), 10.5f);
        g.reduceClipRegion(chamberClip);

        const float floorY = area.getBottom() - 16.0f;
        g.setColour(juce::Colour(0xff2d2016));
        g.fillRoundedRectangle(area.getX() + 48.0f, floorY, area.getWidth() - 96.0f, 8.0f, 3.0f);

        const float tugDroopPx = wobbleNorm * 22.0f + extraTugOffsetPx;
        const float liveShakeY = std::sin(mandrelPhase) * (wobbleNorm * 2.8f);
        const float liveTilt = std::sin(mandrelPhase * 0.5f) * (wobbleNorm * 0.032f) + (extraTugOffsetPx * 0.002f);

        const float baseRestY = area.getBottom() - 62.0f;
        const float baseCurrentY = baseRestY + tugDroopPx + liveShakeY;
        auto drawSpring = [&](float sx)
        {
            juce::Path spring;
            const float topY = baseCurrentY + 26.0f;
            const float botY = floorY + 2.0f;
            const int coils = 5;
            spring.startNewSubPath(sx, topY);
            for (int i = 1; i <= coils; ++i)
            {
                const float t = static_cast<float>(i) / static_cast<float>(coils);
                const float y = topY + t * (botY - topY);
                const float xOff = (i == coils) ? 0.0f : ((i % 2 == 0) ? -7.0f : 7.0f);
                spring.lineTo(sx + xOff, y);
            }
            g.setColour(dragging ? juce::Colour(0xfff0c96e) : juce::Colour(0xffa6803d));
            g.strokePath(spring, juce::PathStrokeType(2.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        };
        drawSpring(area.getCentreX() - 95.0f);
        drawSpring(area.getCentreX() + 95.0f);

        g.saveState();
        const float pivotX = area.getCentreX();
        const float pivotY = baseCurrentY;
        g.addTransform(juce::AffineTransform::rotation(liveTilt, pivotX, pivotY));

        // -----------------------------------------------------------------
        // A. Reactive Brass Morning-Glory Acoustic Horn (+75% Expanded Max Size!)
        // -----------------------------------------------------------------
        const float hornScale = 0.54f + 1.18f * hornNorm; // Grows up to 1.72x massive concert horn at 100%
        const float hornMountX = pivotX - 24.0f;
        const float hornMountY = baseCurrentY - 64.0f;
        const float bellX = pivotX + 86.0f + 94.0f * hornNorm;
        const float bellY = baseCurrentY - (92.0f + 32.0f * hornNorm);
        const float bellPulse = 1.0f + liveLevel * (0.025f + 0.065f * hornNorm);
        const float bellRx = (22.0f * hornScale) * bellPulse;
        const float bellRy = (48.0f * hornScale) * bellPulse;

        // Adaptive brass support crane arm that rises & extends with horn size
        const float craneTopY = hornMountY - (34.0f + 46.0f * hornNorm);
        const float craneHookX = pivotX + 24.0f + 44.0f * hornNorm;
        const float craneTipY = craneTopY - (8.0f + 12.0f * hornNorm);
        const float hornMidTopY = hornMountY - (14.0f + 24.0f * hornNorm);

        g.setColour(juce::Colour(0xff3a2f26));
        g.drawLine(pivotX - 102.0f, baseCurrentY - 16.0f, pivotX - 102.0f, craneTopY, 4.5f);
        g.drawLine(pivotX - 102.0f, craneTopY, craneHookX, craneTipY, 3.5f);
        g.setColour(juce::Colour(0xffc99a45));
        g.drawLine(craneHookX, craneTipY, craneHookX, hornMidTopY, 2.0f);

        // Acoustic brass horn projection wave arcs
        if (hornNorm > 0.10f)
        {
            const float waveStrength = hornNorm * (0.14f + 0.70f * liveLevel);
            const float wavePhase = std::fmod(mandrelPhase / juce::MathConstants<float>::twoPi, 1.0f);
            for (int w = 0; w < 3; ++w)
            {
                const float prog = std::fmod(wavePhase + static_cast<float>(w) * 0.333f, 1.0f);
                const float r = bellRy * 0.68f + prog * (16.0f + 28.0f * hornNorm);
                const float alpha = (1.0f - prog) * waveStrength * 0.44f;

                juce::Path arc;
                arc.addCentredArc(bellX + 6.0f, bellY, r * 0.50f, r, 0.0f,
                                  -juce::MathConstants<float>::pi * 0.25f,
                                  juce::MathConstants<float>::pi * 0.25f, true);
                g.setColour(juce::Colour(0xfff6d57a).withAlpha(alpha));
                g.strokePath(arc, juce::PathStrokeType(1.6f));
            }
        }

        // Flared horn cone body
        juce::Path hornBody;
        hornBody.startNewSubPath(hornMountX, hornMountY - 7.0f);
        hornBody.quadraticTo(pivotX + 36.0f + 22.0f * hornNorm, hornMountY - (16.0f + 16.0f * hornNorm),
                             bellX, bellY - bellRy);
        hornBody.lineTo(bellX, bellY + bellRy);
        hornBody.quadraticTo(pivotX + 44.0f + 20.0f * hornNorm, hornMountY + (8.0f + 12.0f * hornNorm),
                             hornMountX, hornMountY + 7.0f);
        hornBody.closeSubPath();

        const auto hornHi = juce::Colour(0xff9b7d4e).interpolatedWith(juce::Colour(0xffffe494), hornNorm);
        const auto hornMid = juce::Colour(0xff6e5430).interpolatedWith(juce::Colour(0xffdca843), hornNorm);
        const auto hornLow = juce::Colour(0xff3c2b17).interpolatedWith(juce::Colour(0xff8a5d1c), hornNorm);

        juce::ColourGradient hornGrad(
            hornHi, pivotX + 40.0f, bellY - bellRy,
            hornLow, pivotX + 60.0f, bellY + bellRy, false);
        hornGrad.addColour(0.35, hornMid);
        hornGrad.addColour(0.72, hornLow.brighter(0.18f));
        g.setGradientFill(hornGrad);
        g.fillPath(hornBody);

        if (hornNorm > 0.15f)
        {
            juce::Path sheen;
            sheen.startNewSubPath(hornMountX + 8.0f, hornMountY - 2.0f);
            sheen.quadraticTo(pivotX + 44.0f + 12.0f * hornNorm, hornMountY - (10.0f + 8.0f * hornNorm),
                              bellX - 4.0f, bellY - bellRy * 0.36f);
            g.setColour(juce::Colour(0xfffff3c4).withAlpha(0.10f + 0.34f * hornNorm));
            g.strokePath(sheen, juce::PathStrokeType(2.2f));
        }

        g.setColour(juce::Colour(0xff4d3210));
        g.strokePath(hornBody, juce::PathStrokeType(1.6f));

        // Horn bell opening + fluted Morning-Glory interior ribs
        juce::ColourGradient bellInner(
            juce::Colour(0xff1a1007), bellX - bellRx * 0.25f, bellY,
            hornMid.darker(0.20f), bellX + bellRx, bellY, true);
        g.setGradientFill(bellInner);
        g.fillEllipse(bellX - bellRx, bellY - bellRy, bellRx * 2.0f, bellRy * 2.0f);

        if (hornNorm > 0.25f)
        {
            const float throatX = bellX - bellRx * 0.30f;
            g.setColour(hornHi.withAlpha(0.08f + 0.18f * hornNorm));
            for (int r = 0; r < 8; ++r)
            {
                const float ang = (static_cast<float>(r) / 8.0f) * juce::MathConstants<float>::twoPi;
                g.drawLine(throatX, bellY,
                           bellX + std::cos(ang) * bellRx * 0.94f,
                           bellY + std::sin(ang) * bellRy * 0.94f, 1.0f);
            }
        }

        g.setColour(hornHi);
        g.drawEllipse(bellX - bellRx, bellY - bellRy, bellRx * 2.0f, bellRy * 2.0f, 2.2f + 1.6f * hornNorm);

        // -----------------------------------------------------------------
        // B. Mahogany Wooden Base & Cast-Iron Phonograph Deck
        // -----------------------------------------------------------------
        const auto woodBase = juce::Rectangle<float>(pivotX - 134.0f, baseCurrentY - 12.0f, 268.0f, 40.0f);
        juce::ColourGradient woodGrad(
            juce::Colour(0xff6e381e), woodBase.getTopLeft(),
            juce::Colour(0xff36180b), woodBase.getBottomLeft(), false);
        g.setGradientFill(woodGrad);
        g.fillRoundedRectangle(woodBase, 6.0f);

        g.setColour(juce::Colour(0xff8a4a2a));
        g.fillRoundedRectangle(woodBase.expanded(6.0f, 0.0f).withHeight(8.0f), 3.0f);
        g.setColour(juce::Colour(0xff261007));
        g.drawRoundedRectangle(woodBase, 6.0f, 1.8f);

        const auto plaque = juce::Rectangle<float>(pivotX - 58.0f, baseCurrentY + 2.0f, 116.0f, 18.0f);
        g.setColour(juce::Colour(0xffc99c47));
        g.fillRoundedRectangle(plaque, 3.0f);
        g.setColour(juce::Colour(0xff2a190a));
        g.setFont(WaxFont::make(11.5f));
        g.drawText(era.yearLabel + juce::String(" PHONOGRAPH"), plaque, juce::Justification::centred);

        g.setColour(juce::Colour(0xff1a1a1d));
        g.fillRoundedRectangle(pivotX - 118.0f, baseCurrentY - 22.0f, 236.0f, 12.0f, 3.0f);
        g.setColour(juce::Colour(0xffbfa054));
        g.drawHorizontalLine(static_cast<int>(baseCurrentY - 17.0f), pivotX - 110.0f, pivotX + 110.0f);

        const float crankX = pivotX + 134.0f;
        const float crankY = baseCurrentY + 8.0f;
        g.setColour(juce::Colour(0xffc99a45));
        g.drawLine(crankX, crankY, crankX + 16.0f, crankY, 4.0f);
        g.drawLine(crankX + 16.0f, crankY, crankX + 16.0f, crankY - 22.0f, 4.0f);
        g.setColour(juce::Colour(0xff4a2412));
        g.fillRoundedRectangle(crankX + 12.0f, crankY - 28.0f, 18.0f, 8.0f, 3.0f);

        // -----------------------------------------------------------------
        // C. Tapered Brass Mandrel + Spinning Reactive Wax Cylinder
        // -----------------------------------------------------------------
        const float mandrelLeftX = pivotX - 92.0f;
        const float mandrelY = baseCurrentY - 64.0f;
        const float cylW = 112.0f;
        const float cylH = 42.0f + 9.5f * waxNorm;
        const float cylJitterY = std::sin(mandrelPhase) * (wobbleNorm * 2.2f);

        g.setColour(juce::Colour(0xff27272c));
        g.fillRoundedRectangle(mandrelLeftX - 24.0f, baseCurrentY - 76.0f, 22.0f, 56.0f, 4.0f);
        g.setColour(juce::Colour(0xffc99a45));
        g.drawEllipse(mandrelLeftX - 20.0f, mandrelY - 14.0f, 14.0f, 28.0f, 2.0f);

        g.setColour(juce::Colour(0xff27272c));
        g.fillRoundedRectangle(mandrelLeftX + cylW + 10.0f, baseCurrentY - 64.0f, 12.0f, 44.0f, 3.0f);

        g.setColour(juce::Colour(0xffd1a44f));
        g.fillRect(mandrelLeftX - 4.0f, mandrelY - 4.0f + cylJitterY, cylW + 18.0f, 8.0f);

        const float cylX = mandrelLeftX + 2.0f;
        const float cylY = mandrelY - cylH * 0.5f + cylJitterY;

        const juce::Colour eraBody(era.cylinderBodyHex);
        const juce::Colour eraHi(era.cylinderHighlightHex);
        const juce::Colour bodyCol = eraBody.interpolatedWith(juce::Colour(0xff865828), waxNorm * 0.22f)
                                         .interpolatedWith(juce::Colour(0xff5c554d), wearNorm * 0.20f);
        const juce::Colour hiCol = eraHi.interpolatedWith(juce::Colour(0xffd8a862), waxNorm * 0.20f)
                                       .interpolatedWith(bodyCol.brighter(0.14f), wearNorm * 0.50f);

        const float phaseNorm = std::fmod(mandrelPhase / juce::MathConstants<float>::twoPi, 1.0f);
        const float spinOffset = 0.28f + 0.08f * std::sin(mandrelPhase);

        juce::ColourGradient cylGrad(
            bodyCol.darker(0.55f), cylX, cylY,
            bodyCol.darker(0.60f), cylX, cylY + cylH, false);
        cylGrad.addColour(spinOffset, hiCol.brighter(0.12f * (1.0f - wearNorm * 0.65f)));
        cylGrad.addColour(0.58, bodyCol);
        cylGrad.addColour(0.85, bodyCol.darker(0.25f));

        juce::Path cylPath;
        cylPath.addRoundedRectangle(cylX, cylY, cylW, cylH, 6.0f);
        g.setGradientFill(cylGrad);
        g.fillPath(cylPath);

        g.saveState();
        g.reduceClipRegion(cylPath);

        // 1. Rotating helical grooves (subtly deeper/chunkier as WAX rises)
        const float grooveStep = 5.8f - waxNorm * 1.25f;
        const float grooveThick = 0.75f + waxNorm * 1.15f;
        const float phaseShift = phaseNorm * grooveStep;
        g.setColour(juce::Colours::black.withAlpha(0.14f + 0.17f * waxNorm));
        for (float gx = cylX - grooveStep + phaseShift; gx < cylX + cylW + grooveStep; gx += grooveStep)
            g.drawLine(gx, cylY, gx + 1.8f, cylY + cylH, grooveThick);

        if (waxNorm > 0.20f)
        {
            const float bandY = cylY + cylH * (0.22f + 0.08f * std::sin(mandrelPhase));
            juce::ColourGradient waxSheen(
                hiCol.brighter(0.20f).withAlpha(0.0f), cylX, bandY - 8.0f,
                hiCol.brighter(0.20f).withAlpha(0.0f), cylX, bandY + 8.0f, false);
            waxSheen.addColour(0.5, hiCol.brighter(0.25f).withAlpha(0.17f * waxNorm));
            g.setGradientFill(waxSheen);
            g.fillRect(cylX, bandY - 8.0f, cylW, 16.0f);
        }

        // 2. Subtle WEAR: soft matte played-groove patina + hair-thin micro-scuffs
        if (wearNorm > 0.04f)
        {
            juce::ColourGradient matteBand(
                juce::Colour(0xffd4cab8).withAlpha(0.0f), cylX, cylY,
                juce::Colour(0xffd4cab8).withAlpha(0.0f), cylX + cylW, cylY, false);
            matteBand.addColour(0.30, juce::Colour(0xffd4cab8).withAlpha(0.11f * wearNorm));
            matteBand.addColour(0.65, juce::Colour(0xffd4cab8).withAlpha(0.08f * wearNorm));
            g.setGradientFill(matteBand);
            g.fillRect(cylX, cylY, cylW, cylH);

            static constexpr float scuffX[5] = {0.14f, 0.34f, 0.52f, 0.70f, 0.83f};
            static constexpr float scuffY[5] = {0.18f, 0.58f, 0.34f, 0.76f, 0.44f};
            static constexpr float scuffW[5] = {9.0f, 13.0f, 8.0f, 11.0f, 9.0f};

            for (int i = 0; i < 5; ++i)
            {
                const float sx = cylX + scuffX[i] * cylW;
                const float sy = cylY + std::fmod(scuffY[i] + phaseNorm, 1.0f) * cylH;
                g.setColour(juce::Colour(0xffe8e0d2).withAlpha(0.06f + 0.20f * wearNorm));
                g.drawLine(sx, sy, sx + scuffW[i], sy + 1.2f, 0.65f);
            }
        }

        // 3. Subtle MOLD: soft feathered radial chalky-sage haze
        if (moldNorm > 0.03f)
        {
            static constexpr float bloomX[5] = {0.18f, 0.42f, 0.66f, 0.28f, 0.78f};
            static constexpr float bloomY[5] = {0.22f, 0.65f, 0.36f, 0.82f, 0.54f};
            static constexpr float bloomR[5] = {16.0f, 20.0f, 15.0f, 18.0f, 16.0f};

            for (int i = 0; i < 5; ++i)
            {
                const float mx = cylX + bloomX[i] * cylW;
                const float my = cylY + std::fmod(bloomY[i] + phaseNorm, 1.0f) * cylH;
                const float r = bloomR[i] * (0.55f + 0.55f * moldNorm);

                juce::ColourGradient haze(
                    juce::Colour(0xffcdd9be).withAlpha(0.04f + 0.24f * moldNorm), mx, my,
                    juce::Colour(0xffcdd9be).withAlpha(0.0f), mx + r, my, true);
                g.setGradientFill(haze);
                g.fillEllipse(mx - r, my - r * 0.68f, r * 2.0f, r * 1.36f);
            }
        }

        const float seamY = cylY + phaseNorm * cylH;
        g.setColour(hiCol.withAlpha(0.16f));
        g.drawHorizontalLine(static_cast<int>(seamY), cylX + 4.0f, cylX + cylW - 4.0f);
        g.restoreState();

        // Cylinder end rim
        g.setColour(bodyCol.brighter(0.1f));
        g.fillEllipse(cylX + cylW - 6.0f, cylY, 12.0f, cylH);
        g.setColour(juce::Colour(0xffd8cbb4));
        g.fillEllipse(cylX + cylW - 3.0f, cylY + 10.0f, 6.0f, cylH - 20.0f);

        // -----------------------------------------------------------------
        // D. Reproducer Carriage & Clean Sapphire Stylus
        // -----------------------------------------------------------------
        const float repX = cylX + cylW * 0.48f;
        const float repY = cylY - 8.0f;

        g.setColour(juce::Colour(0xffbfa054));
        g.fillRect(mandrelLeftX - 4.0f, baseCurrentY - 34.0f, cylW + 22.0f, 4.0f);

        g.setColour(juce::Colour(0xffd8aa50));
        g.fillEllipse(repX - 14.0f, repY - 12.0f, 28.0f, 24.0f);
        g.setColour(juce::Colour(0xff4d3412));
        g.drawEllipse(repX - 14.0f, repY - 12.0f, 28.0f, 24.0f, 2.0f);

        g.setColour(juce::Colour(0xffebe2cf));
        g.drawLine(repX, repY + 6.0f, repX, cylY + 3.0f, 2.0f);

        g.restoreState(); // end tilt transform
        g.restoreState(); // end chamber clip

        // Outer showcase border
        g.setColour(juce::Colour(0xff5c4328));
        g.drawRoundedRectangle(area, 12.0f, 1.5f);

        // -----------------------------------------------------------------
        // E. Interactive Tug & Era Default Reset Hint
        // -----------------------------------------------------------------
        g.setFont(WaxFont::make(12.0f));
        g.setColour(dragging ? juce::Colour(0xfff4cf78)
                             : (hovered ? juce::Colour(0xffd6b576) : juce::Colour(0xff947b59)));
        const juce::String hint = dragging
                                      ? ("TUGGING WOBBLE: " + juce::String(static_cast<int>(std::round(wobblePercent))) + "%  (RELEASE TO SPRING BACK)")
                                      : "DOUBLE-CLICK TO RESET ERA DEFAULTS";
        g.drawText(hint, area.withTrimmedTop(7.0f).withHeight(17.0f), juce::Justification::centred);
    }

private:
    int eraIndex = 0;
    float wobblePercent = 30.0f;
    float waxPercent = 72.0f;
    float hornPercent = 52.0f;
    float wearPercent = 52.0f;
    float moldPercent = 22.0f;
    float liveLevel = 0.0f;
    float mandrelPhase = 0.0f;

    bool hovered = false;
    bool dragging = false;
    float dragStartY = 0.0f;
    float dragStartWobble = 30.0f;
    float extraTugOffsetPx = 0.0f;
};