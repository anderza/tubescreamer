#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_dsp/juce_dsp.h>
class Pedal final : public juce::AudioProcessor {
public:
 juce::AudioProcessorValueTreeState params{*this,nullptr,"Parameters",layout()};
 static juce::AudioProcessorValueTreeState::ParameterLayout layout(){
 using namespace juce; AudioProcessorValueTreeState::ParameterLayout p;
 for(auto id: {"drive","tone","level"}) p.add(std::make_unique<AudioParameterFloat>(ParameterID{id,1},String(id).toUpperCase(),NormalisableRange<float>(0,1),String(id)=="drive"?.35f:String(id)=="tone"?.55f:.65f));
 p.add(std::make_unique<AudioParameterBool>(ParameterID{"bypass",1},"Bypass",false)); return p;
 }
 Pedal():AudioProcessor(BusesProperties().withInput("Input",juce::AudioChannelSet::stereo(),true).withOutput("Output",juce::AudioChannelSet::stereo(),true)){}
 const juce::String getName() const override{return "Tube Screamer";} bool acceptsMidi() const override{return false;} bool producesMidi() const override{return false;} double getTailLengthSeconds() const override{return 0;} int getNumPrograms() override{return 1;} int getCurrentProgram() override{return 0;} void setCurrentProgram(int) override{} const juce::String getProgramName(int) override{return {};} void changeProgramName(int,const juce::String&) override{}
 bool isBusesLayoutSupported(const BusesLayout& l) const override {auto s=l.getMainOutputChannelSet();return (s==juce::AudioChannelSet::mono()||s==juce::AudioChannelSet::stereo())&&s==l.getMainInputChannelSet();}
 void prepareToPlay(double s,int) override {sr=s; for(auto& x:low)x=0;for(auto& x:high)x=0;for(auto& x:previous)x=0;mix.reset(s,.015);mix.setCurrentAndTargetValue(params.getRawParameterValue("bypass")->load()>.5f?0.f:1.f);}
 void releaseResources() override{}
 void processBlock(juce::AudioBuffer<float>& b,juce::MidiBuffer&) override {juce::ScopedNoDenormals guard;auto d=params.getRawParameterValue("drive")->load();auto t=params.getRawParameterValue("tone")->load();auto l=params.getRawParameterValue("level")->load();mix.setTargetValue(params.getRawParameterValue("bypass")->load()>0.5f?0.f:1.f);float a=1-std::exp(-6.2831853f*720.f/(float)sr),c=1-std::exp(-6.2831853f*(700+5500*t)/(float)sr);float gain=1+18*d;for(int i=0;i<b.getNumSamples();++i){float m=mix.getNextValue();for(int ch=0;ch<b.getNumChannels()&&ch<2;++ch){float x=b.getSample(ch,i);float v=0;for(int k=1;k<=4;++k){float z=previous[ch]+(x-previous[ch])*k*.25f;low[ch]+=a*.25f*(z-low[ch]);float w=std::tanh((z+(z-low[ch])*gain)*2.5f)*.65f;high[ch]+=c*.25f*(w-high[ch]);v+=high[ch]*.25f;}previous[ch]=x;b.setSample(ch,i,x*(1-m)+v*l*2*m);}}}
 bool hasEditor() const override{return true;} juce::AudioProcessorEditor* createEditor() override;
 void getStateInformation(juce::MemoryBlock& b) override{if(auto x=params.copyState().createXml())copyXmlToBinary(*x,b);} void setStateInformation(const void* d,int n) override{if(auto x=getXmlFromBinary(d,n))if(x->hasTagName(params.state.getType()))params.replaceState(juce::ValueTree::fromXml(*x));}
 juce::AudioProcessorParameter* getBypassParameter() const override{return params.getParameter("bypass");}
private:double sr=44100;float low[2]{},high[2]{},previous[2]{};juce::SmoothedValue<float> mix;
};
class Editor final:public juce::AudioProcessorEditor,private juce::Timer {
 Pedal& p;int selected=-1;float start=0;int y=0;const char* ids[3]={"drive","tone","level"};
 float value(int i){return p.params.getRawParameterValue(ids[i])->load();}
 void change(int i,float v){p.params.getParameter(ids[i])->setValueNotifyingHost(juce::jlimit(0.f,1.f,v));repaint();}
 int hit(juce::Point<int> pt){for(int i=0;i<3;++i)if(juce::Point<float>(102+158*i,152).getDistanceFrom(pt.toFloat())<66)return i;return -1;}
public:Editor(Pedal& x):AudioProcessorEditor(x),p(x){setSize(520,692);startTimerHz(30);}
 void paint(juce::Graphics& g) override{
 using namespace juce;
 g.fillAll(Colour(0xff171a1b));g.setGradientFill(ColourGradient(Colour(0xff72a961),15,10,Colour(0xff245c31),505,680,false));g.fillRoundedRectangle(5,5,510,682,18);
 g.setColour(Colour(0xff83a68a));g.drawRoundedRectangle(5,5,510,682,18,2);
 g.setGradientFill(ColourGradient(Colours::white.withAlpha(.18f),0,8,Colours::transparentWhite,0,150,false));g.fillRoundedRectangle(10,10,500,150,15);
 for(int sx:{30,490})for(int sy:{30,662}){g.setGradientFill(ColourGradient(Colours::white,(float)sx-6,(float)sy-6,Colours::darkgrey,(float)sx+6,(float)sy+6,false));g.fillEllipse((float)sx-10,(float)sy-10,20,20);g.setColour(Colours::darkgrey);g.drawLine((float)sx-5,(float)sy+4,(float)sx+5,(float)sy-4,3);}
 for(int i=0;i<3;++i){float x=102+158*i;g.setColour(Colours::white);g.setFont(20);g.drawText(String(ids[i]).toUpperCase(),Rectangle<int>((int)x-60,53,120,30),Justification::centred,false);g.setColour(Colour(0xff171817));g.fillEllipse(x-62,90,124,124);
 for(int j=0;j<30;++j){float a=degreesToRadians(j*12.f);g.setColour(Colour(0xff525552));g.drawLine(x+std::sin(a)*51,152-std::cos(a)*51,x+std::sin(a)*59,152-std::cos(a)*59,3);}
 g.setGradientFill(ColourGradient(Colour(0xff555855),x-30,120,Colour(0xff191b19),x+38,192,false));g.fillEllipse(x-48,104,96,96);float a=degreesToRadians(value(i)*270-135);g.setColour(Colours::white);g.drawLine(x+std::sin(a)*22,152-std::cos(a)*22,x+std::sin(a)*48,152-std::cos(a)*48,6);g.setFont(19);g.drawText(String(roundToInt(value(i)*100))+"%",Rectangle<int>((int)x-40,220,80,22),Justification::centred,false);}
 g.setColour(Colour(0xffe5ecd9));g.setFont(20);g.drawText("ANDERZA / TS-808 STYLE",0,260,520,30,Justification::centred);g.setColour(Colours::white);g.setFont(FontOptions(44.f,Font::bold|Font::italic));g.drawText("TUBE SCREAMER",0,302,520,58,Justification::centred);g.setFont(20);g.drawText("O V E R D R I V E",0,355,520,28,Justification::centred);
 bool on=p.params.getRawParameterValue("bypass")->load()<.5f;if(on){g.setColour(Colour(0x35ff3322));g.fillEllipse(240,390,40,40);}g.setColour(on?Colour(0xffff5040):Colour(0xff582522));g.fillEllipse(250,400,20,20);
 g.setColour(Colour(0xff202220));g.fillRoundedRectangle(36,450,448,176,12);g.setColour(Colour(0xff424542));for(int j=458;j<620;j+=14)g.drawHorizontalLine(j,43.f,477.f);g.setColour(Colour(0xffdddddd));g.setFont(28);g.drawText("ON / OFF",36,450,448,176,Justification::centred);}
 void mouseDown(const juce::MouseEvent& e) override{selected=hit(e.getPosition());if(selected>=0){start=value(selected);y=e.y;p.params.getParameter(ids[selected])->beginChangeGesture();}else if(e.x>36&&e.x<484&&e.y>450&&e.y<626){auto* q=p.params.getParameter("bypass");q->beginChangeGesture();q->setValueNotifyingHost(1-q->getValue());q->endChangeGesture();repaint();}}
 void mouseDrag(const juce::MouseEvent& e) override{if(selected>=0)change(selected,start+(y-e.y)*.005f);}void mouseUp(const juce::MouseEvent&) override{if(selected>=0)p.params.getParameter(ids[selected])->endChangeGesture();selected=-1;}
 void mouseWheelMove(const juce::MouseEvent& e,const juce::MouseWheelDetails& w) override{int i=hit(e.getPosition());if(i>=0){auto* q=p.params.getParameter(ids[i]);q->beginChangeGesture();change(i,value(i)+w.deltaY*.1f);q->endChangeGesture();}}
 void timerCallback() override{repaint();}
};
juce::AudioProcessorEditor* Pedal::createEditor(){return new Editor(*this);}juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter(){return new Pedal();}
