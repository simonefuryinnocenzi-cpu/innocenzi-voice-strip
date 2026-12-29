#include "PluginProcessor.h"
#include "PluginEditor.h"
InnocenziTabToMidiProcessor::InnocenziTabToMidiProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)) {}
juce::AudioProcessorEditor* InnocenziTabToMidiProcessor::createEditor()
{ return new InnocenziTabToMidiEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{ return new InnocenziTabToMidiProcessor(); }
