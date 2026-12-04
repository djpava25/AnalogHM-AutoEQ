#include "../Source/PluginProcessor.h"
#include <iostream>
#include <random>

namespace
{
bool saveEditor(juce::AudioProcessorEditor& editor, const juce::String& filename)
{
    auto image = editor.createComponentSnapshot(editor.getLocalBounds(), true, 1.5f);
    if (!image.isValid()) return false;
    auto dest = juce::File::getCurrentWorkingDirectory().getChildFile("captures");
    if (!dest.createDirectory()) return false;
    const auto file = dest.getChildFile(filename);
    auto output = file.createOutputStream();
    if (output == nullptr) return false;
    juce::PNGImageFormat png;
    const bool ok = png.writeImageToStream(image, *output);
    output->flush();
    std::cout << filename << " " << image.getWidth() << "x" << image.getHeight() << std::endl;
    return ok && output->getStatus().wasOk();
}
}

int captureEditor()
{
    juce::ScopedJuceInitialiser_GUI gui;
    AnalogHMAutoEQAudioProcessor processor;
    constexpr int sampleRate = 48000, block = 480;
    processor.setRateAndBufferSizeDetails(sampleRate, block);
    processor.prepareToPlay(sampleRate, block);
    std::unique_ptr<juce::AudioProcessorEditor> editor(processor.createEditor());
    editor->setVisible(true);
    if (!saveEditor(*editor,"AnalogHM-AutoEQ-Inicio.png")) return 1;

    // Illustrate a normal capture with a voiced, amplitude-modulated test signal.
    processor.setValue("PROFILE",3);
    processor.setValue("STYLE",1);
    processor.setValue("LMF_GAIN",-2);
    processor.setValue("HMF_GAIN",2);
    processor.learn(true);
    juce::AudioBuffer<float> data(2,block);
    juce::MidiBuffer midi;
    std::mt19937 rng(58);
    std::uniform_real_distribution<double> noise(-.008,.008);
    double phase=0;
    const auto tau=juce::MathConstants<double>::twoPi;
    for (int k=0; k<1100; ++k)
    {
        for (int i=0; i<block; ++i)
        {
            const double t=(k*block+i)/double(sampleRate);
            const double f=153+13*std::sin(tau*.65*t)+3*std::sin(tau*4.9*t);
            phase=std::fmod(phase+tau*f/sampleRate,tau);
            const double envelope=.6+.28*std::sin(tau*2.4*t);
            double sample=0;
            for (int h=1; h<54; ++h)
            {
                const double hz=f*h;
                const auto peak=[hz](double centre,double width){
                    const double x=(hz-centre)/width;
                    return std::exp(-.5*x*x);
                };
                const double weight=(.35+2.3*peak(680,125)+2.1*peak(1510,220)+1.6*peak(2950,250))/h;
                sample+=weight*std::sin(phase*h);
            }
            const float x=float(.32*sample*envelope+noise(rng));
            data.setSample(0,i,x);
            data.setSample(1,i,x*.97f);
        }
        processor.processBlock(data,midi);
    }
    int result=2;
    juce::Timer::callAfterDelay(750,[&]{
        if (processor.hasCapture() && saveEditor(*editor,"AnalogHM-AutoEQ-Interfaz.png")) result=0;
        juce::MessageManager::getInstance()->stopDispatchLoop();
    });
    juce::MessageManager::getInstance()->runDispatchLoop();
    return result;
}
