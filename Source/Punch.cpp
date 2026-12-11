#include <juce_audio_utils/juce_audio_utils.h>
#include <BinaryData.h>
#include <array>
#include <cmath>
using namespace juce;
struct Peak { float input{}, output{}; };
class Punch final : public AudioProcessor {
public:
 AudioProcessorValueTreeState state{*this,nullptr,"PunchState",{
   std::make_unique<AudioParameterFloat>(ParameterID{"punch",1},"PUNCH",NormalisableRange<float>(-100,100),0),
   std::make_unique<AudioParameterBool>(ParameterID{"bypass",1},"Bypass",false)}};
 std::array<Peak,1024> history{};
 AbstractFifo fifo{1024};
 Punch():AudioProcessor(BusesProperties().withInput("Input",AudioChannelSet::stereo(),true).withOutput("Output",AudioChannelSet::stereo(),true)){}
 const String getName() const override{return "PUNCH";}
 bool acceptsMidi() const override{return false;}
 bool producesMidi() const override{return false;}
 bool isMidiEffect() const override{return false;}
 double getTailLengthSeconds() const override{return 0;}
 bool isBusesLayoutSupported(const BusesLayout& l) const override{return l.getMainInputChannelSet()==l.getMainOutputChannelSet() && (l.getMainOutputChannelSet()==AudioChannelSet::mono()||l.getMainOutputChannelSet()==AudioChannelSet::stereo());}
 int getNumPrograms() override{return 1;} int getCurrentProgram() override{return 0;} void setCurrentProgram(int) override{}
 const String getProgramName(int) override{return {};} void changeProgramName(int,const String&) override{}
 AudioProcessorParameter* getBypassParameter() const override{return state.getParameter("bypass");}
 void prepareToPlay(double sr,int) override{
   auto coeff=[sr](double ms){return float(std::exp(-1000.0/(ms*sr)));};
   attack=coeff(0.5); release=coeff(14); slowCoeff=coeff(28);
   fast=slow=0; peak={}; count=0; window=jmax(1,roundToInt(sr*0.001));fifo.reset();
   amount.reset(sr,0.015);amount.setCurrentAndTargetValue(target());
 }
 void releaseResources() override{}
 float target() const{return state.getRawParameterValue("bypass")->load()>0.5f?0:state.getRawParameterValue("punch")->load()/100.f;}
 void processBlock(AudioBuffer<float>& b,MidiBuffer&) override{render(b,target());}
 void processBlockBypassed(AudioBuffer<float>& b,MidiBuffer&) override{render(b,0);}
 void render(AudioBuffer<float>& b,float goal){
   ScopedNoDenormals guard; amount.setTargetValue(goal);auto ch=b.getArrayOfWritePointers();
   for(int i=0;i<b.getNumSamples();++i){
     float level=0;for(int c=0;c<b.getNumChannels();++c){if(!std::isfinite(ch[c][i]))ch[c][i]=0;level=jmax(level,std::abs(ch[c][i]));}
     fast=level+(fast-level)*(level>fast?attack:release);slow=level+(slow-level)*slowCoeff;
     float onset=jlimit(0.f,1.f,(fast-slow)/jmax(0.0001f,fast));
     float a=amount.getNextValue();float gain=Decibels::decibelsToGain(onset*a*(a<0?12.f:6.f));
     for(int c=0;c<b.getNumChannels();++c)ch[c][i]*=gain;
     peak.input=jmax(peak.input,level);peak.output=jmax(peak.output,level*gain);
     if(++count>=window){int p,n,q,m;fifo.prepareToWrite(1,p,n,q,m);if(n){history[(size_t)p]=peak;fifo.finishedWrite(1);}count=0;peak={};}
   }
 }
 void getStateInformation(MemoryBlock& b) override{if(auto xml=state.copyState().createXml())copyXmlToBinary(*xml,b);}
 void setStateInformation(const void* d,int n) override{if(auto xml=getXmlFromBinary(d,n))if(xml->hasTagName("PunchState"))state.replaceState(ValueTree::fromXml(*xml));}
 bool hasEditor() const override{return true;} AudioProcessorEditor* createEditor() override;
private:
 SmoothedValue<float> amount;float fast{},slow{},attack{},release{},slowCoeff{};int count{},window{1};Peak peak{};
};
struct DialStyle : LookAndFeel_V4 {
 Image cap=ImageFileFormat::loadFrom(BinaryData::cap3x_png,BinaryData::cap3x_pngSize);
 void drawRotarySlider(Graphics& g,int,int,int,int,float pos,float,float,Slider& s) override{
   float k=s.getWidth()/284.f;Graphics::ScopedSaveState save(g);g.addTransform(AffineTransform::scale(k));
   const Point<float> pivot{142,142};float a=(pos*2-1)*MathConstants<float>::pi*0.75f;
   auto point=[&](float r,float angle){return pivot.getPointOnCircumference(r,angle);};
   for(int i=-12;i<=12;++i){float t=i*MathConstants<float>::pi/16;g.setColour(Colours::black.withAlpha(.66f));g.drawLine({point(127,t),point(i==0?141:135,t)},i==0?3.f:1.f);}
   Path arc;arc.addCentredArc(142,142,128,128,0,jmin(0.f,a),jmax(0.f,a),true);g.setColour(Colour(0xffffebc9));g.strokePath(arc,PathStrokeType(3));
   g.drawImage(cap,Rectangle<float>(30,32,224,224));
   g.setColour(Colours::black);g.drawLine({point(46,a),point(98,a)},4);
   if(s.hasKeyboardFocus(true)){g.setColour(Colours::white);g.drawEllipse(29,29,226,226,2);}
 }
};
class Editor final : public AudioProcessorEditor,private Timer {
 Punch& proc; Image panel; DialStyle style;Slider knob;ComboBox presets;TextButton previous{"<"},next{">"};ToggleButton bypass{"BYPASS"};
 using Attach=AudioProcessorValueTreeState;std::unique_ptr<Attach::SliderAttachment> ka;std::unique_ptr<Attach::ButtonAttachment> ba;
 std::vector<std::pair<String,float>> entries;std::array<Peak,128> trace{};int head=0;
 File bank=File::getSpecialLocation(File::userApplicationDataDirectory).getChildFile("D.A PRODUCTION/PUNCH/user-presets.xml");
 void select(int idx){if(idx<0||idx>=(int)entries.size())return;auto* p=proc.state.getParameter("punch");p->beginChangeGesture();p->setValueNotifyingHost(p->convertTo0to1(entries[idx].second));p->endChangeGesture();presets.setSelectedId(idx+1,dontSendNotification);}
 void add(String name,float v){entries.emplace_back(name,v);presets.addItem(name,(int)entries.size());}
 void timerCallback() override{
   int p,n,q,m;proc.fifo.prepareToRead(proc.fifo.getNumReady(),p,n,q,m);
   auto append=[&](int start,int size){for(int i=0;i<size;++i){trace[head]=proc.history[(size_t)(start+i)];head=(head+1)%128;}};
   append(p,n);append(q,m);proc.fifo.finishedRead(n+m);
   int id=presets.getSelectedId();float v=proc.state.getRawParameterValue("punch")->load();
   if(id<=0||id>(int)entries.size()||std::abs(entries[id-1].second-v)>.01f){int match=0;for(size_t i=0;i<entries.size();i++)if(std::abs(entries[i].second-v)<.01f){match=(int)i+1;break;}presets.setSelectedId(match,dontSendNotification);}
   repaint();
 }
public:
 explicit Editor(Punch& p):AudioProcessorEditor(p),proc(p),panel(ImageFileFormat::loadFrom(BinaryData::panel3x_png,BinaryData::panel3x_pngSize)){
   for(Component* c:std::array<Component*,5>{&knob,&presets,&previous,&next,&bypass})addAndMakeVisible(c);
   knob.setLookAndFeel(&style);knob.setName("PUNCH");knob.setSliderStyle(Slider::RotaryVerticalDrag);knob.setTextBoxStyle(Slider::NoTextBox,false,0,0);knob.setDoubleClickReturnValue(true,0);knob.setWantsKeyboardFocus(true);knob.setTextValueSuffix("%");knob.setTooltip("PUNCH: drag to adjust, double-click for neutral");
   ka=std::make_unique<Attach::SliderAttachment>(p.state,"punch",knob);ba=std::make_unique<Attach::ButtonAttachment>(p.state,"bypass",bypass);
   bypass.setColour(ToggleButton::textColourId,Colours::black);bypass.setColour(ToggleButton::tickColourId,Colours::black);
   add("NEUTRAL",0);add("TIGHT DRUM ATTACK",65);
   for(int v=-100;v<=100;v+=4)if(v!=0&&v!=-96&&v!=96)add((v<0?String("SOFTEN "):String("ENHANCE +"))+String(v)+"%",(float)v);
   if(auto xml=XmlDocument::parse(bank))if(xml->hasTagName("UserPresets")&&xml->getIntAttribute("version")==1)for(auto* child:xml->getChildIterator()){auto v=child->getDoubleAttribute("value",101);if(v>=-100&&v<=100)add(child->getStringAttribute("name"),(float)v);}
   presets.addSeparator();presets.addItem("Save current setting",100000);presets.setTextWhenNothingSelected("CUSTOM");
   presets.onChange=[this]{int id=presets.getSelectedId();if(id!=100000){select(id-1);return;}
     float v=(float)knob.getValue();auto xml=XmlDocument::parse(bank);if(!xml||!xml->hasTagName("UserPresets"))xml=std::make_unique<XmlElement>("UserPresets");xml->setAttribute("version",1);String name="USER "+String(xml->getNumChildElements()+1)+"  "+String(v,1)+"%";
     auto* child=xml->createNewChildElement("Preset");child->setAttribute("name",name);child->setAttribute("value",(double)v);
     if(bank.getParentDirectory().createDirectory().wasOk()&&xml->writeTo(bank)){add(name,v);select((int)entries.size()-1);}else presets.setSelectedId(0,dontSendNotification);
   };
   previous.onClick=[this]{select(jmax(0,presets.getSelectedId()-2));};next.onClick=[this]{select(jmin((int)entries.size()-1,presets.getSelectedId()));};
   setResizable(true,true);setResizeLimits(640,400,1600,1000);getConstrainer()->setFixedAspectRatio(1.6);setSize(768,480);startTimerHz(30);
 }
 ~Editor() override{stopTimer();knob.setLookAndFeel(nullptr);}
 void resized() override{float k=getWidth()/768.f;auto place=[k](Component& c,int x,int y,int w,int h){c.setBounds(Rectangle<float>((float)x,(float)y,(float)w,(float)h).transformedBy(AffineTransform::scale(k)).toNearestInt());};
   place(knob,242,104,284,284);place(previous,332,20,30,30);place(presets,362,20,214,30);place(next,576,20,30,30);place(bypass,625,20,84,30);}
 void paint(Graphics& g) override{g.addTransform(AffineTransform::scale(getWidth()/768.f));g.drawImage(panel,Rectangle<float>(0,0,768,480));
   auto label=[&](String s,int x,int y,int w,int h,float size,Colour colour){g.setColour(colour);g.setFont(Font(size,Font::bold));g.drawFittedText(s,x,y,w,h,Justification::centred,1);};
   label("PUNCH",26,10,140,46,30,Colours::black);label("D.A PRODUCTION",180,20,133,30,13,Colours::black);label(bypass.getToggleState()?"ON":"OFF",703,20,42,30,14,Colours::black);
   label("SOFTEN",181,318,90,30,16,Colours::white);label("ENHANCE",484,318,102,30,16,Colours::black);label("PUNCH",312,372,144,36,32,Colours::black);
   g.setColour(Colour(0xff211e1d));g.fillRoundedRectangle(341,414,86,30,7);auto v=knob.getValue();label((v>0?String("+"):String())+String(v,std::abs(v-std::round(v))<0.05?0:1)+"%",340,414,88,30,18,Colours::white);
   float maximum=.03f;for(auto a:trace)maximum=jmax(maximum,jmax(a.input,a.output));
   for(int side=0;side<2;++side){int x=side?565:30;g.setColour(Colour(0xff211d1c));g.fillRoundedRectangle((float)x,171,174,130,10);label(side?"AFTER":"BEFORE",x,174,174,25,14,Colours::white);Path wave;
     for(int i=0;i<128;i++){auto a=trace[(head+i)%128];float px=x+5+i*164.f/127;float py=280-(side?a.output:a.input)*74/maximum;if(i==0)wave.startNewSubPath(px,py);else wave.lineTo(px,py);}g.setColour(Colour(0xffffe8d0));g.strokePath(wave,PathStrokeType(1.4f));}
 }
};
AudioProcessorEditor* Punch::createEditor(){return new Editor(*this);}
AudioProcessor* JUCE_CALLTYPE createPluginFilter(){return new Punch();}
