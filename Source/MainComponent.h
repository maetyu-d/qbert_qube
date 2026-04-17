#pragma once

#include <JuceHeader.h>

class MainComponent final : public juce::Component
{
public:
    MainComponent();

    void paint (juce::Graphics&) override;
    void resized() override;
    void visibilityChanged() override;
    bool keyPressed (const juce::KeyPress&) override;

private:
    static constexpr int gridSize = 5;
    static constexpr int totalCubeCount = gridSize * gridSize;
    static constexpr int classicRows = 7;
    static constexpr int classicCubeCount = (classicRows * (classicRows + 1)) / 2;
    static constexpr int orientationCount = 4;

    enum class GameMode
    {
        qubes,
        classic
    };

    enum class JumpDirection
    {
        upLeft,
        upRight,
        downLeft,
        downRight
    };

    struct CubeState
    {
        int row = 0;
        int column = 0;
        int orientation = 0;
        int targetOrientation = 0;
        bool locked = false;
    };

    struct ClassicCubeState
    {
        int row = 0;
        int column = 0;
        bool changed = false;
        bool locked = false;
    };

    void initialiseLevel();
    void initialiseQubesLevel();
    void initialiseClassicLevel();
    void rebuildLocks();
    void rebuildClassicProgress();
    int countCompletedLines() const;
    bool movePlayer (JumpDirection);
    bool movePlayerQubes (JumpDirection);
    bool movePlayerClassic (JumpDirection);
    float sceneScale() const;
    juce::Point<float> cubeTopCenter (int row, int column) const;
    juce::Point<float> classicCubeTopCenter (int row, int column) const;
    CubeState& cubeAt (int row, int column);
    const CubeState& cubeAt (int row, int column) const;
    ClassicCubeState& classicCubeAt (int row, int column);
    const ClassicCubeState& classicCubeAt (int row, int column) const;
    void drawBoard (juce::Graphics&);
    void drawClassicBoard (juce::Graphics&);
    void drawCube (juce::Graphics&, const CubeState&, bool isPlayerOnCube, bool miniature);
    void drawCubeAt (juce::Graphics&, juce::Point<float> center, const CubeState&, bool isPlayerOnCube, bool miniature,
                     bool showArrow = true, bool classicPalette = false) const;
    void drawClassicCube (juce::Graphics&, const ClassicCubeState&, bool isPlayerOnCube);
    void drawTargetPreview (juce::Graphics&);
    void drawHud (juce::Graphics&);
    juce::Colour orientationColour (int orientation) const;
    juce::Path makeTopFace (juce::Point<float> center, float halfWidth, float halfHeight) const;
    int orientationForDirection (JumpDirection) const;
    int classicRowStart (int row) const;
    int classicChangedCount() const;
    juce::String directionHelpText() const;

    GameMode mode = GameMode::qubes;
    std::array<CubeState, totalCubeCount> cubes;
    std::array<ClassicCubeState, classicCubeCount> classicCubes;
    juce::Point<int> playerPosition { 2, 2 };
    int targetOrientation = 0;
    int requiredLines = 1;
    int moveCount = 0;
    int lockedCount = 0;
    int completedLines = 0;
    int classicTargetChanges = classicCubeCount;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MainComponent)
};
