#pragma once
// Plugin <-> yerel AI motoru sözleşmesi (bkz. docs/engine-protocol.md).
// Ses iş parçacığı bu arayüzü asla çağırmaz.
enum class JobType { analyze, separateStems, generateMidi };
struct EngineClient
{
    virtual ~EngineClient() = default;
    virtual bool isConnected() const = 0;
    virtual juce::String submit (JobType, const juce::var& request) = 0;
    virtual void cancel (const juce::String& jobId) = 0;
};
struct OfflineEngine : EngineClient
{
    bool isConnected() const override { return false; }
    juce::String submit (JobType, const juce::var&) override { return {}; }
    void cancel (const juce::String&) override {}
};
