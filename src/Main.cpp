#include "Widgets.h"
namespace xm {
class Application final : public JUCEApplication {
public:
    const String getApplicationName() override {return "XandMe Equalizer";}
    const String getApplicationVersion() override {return "0.1.0";}
    bool moreThanOneInstanceAllowed() override {return true;} // the same binary is used for isolated probes
    void initialise(const String&) override {
        auto args=getCommandLineParameterArray();
        if(!home().createDirectory().wasOk()){setApplicationReturnValue(10);quit();return;}
        if(args.size()==3&&args[0]=="--probe") {
            auto result=probe(args[1].unquoted(),File(args[2].unquoted()));
            setApplicationReturnValue(result);quit();return;
        }
        if(args.size()==3&&args[0]=="--verify-plugin"){
            auto result=verifyPlugin(File(args[1].unquoted()),File(args[2].unquoted()));
            setApplicationReturnValue(result);quit();return;
        }
        setApplicationReturnValue(stateChecks()&&logo().isValid()?0:3);quit();
    }
    void shutdown() override {}
};
}
START_JUCE_APPLICATION(xm::Application)
