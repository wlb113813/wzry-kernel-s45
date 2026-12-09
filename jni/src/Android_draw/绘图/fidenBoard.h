#include <string>
namespace fidenBoard{
    enum flags{
        flags_default = 0,
        flags_Numbers = 1,
        flags_Chinese = 2
    };
    class Size {
    public:
        int width = 800, height = 800;
    };
    Size size;
    class InputText {
    private:
        std::string text = "";
    public:
        void setText(std::string val) { text = val; }
        std::string getText() { return this->text; }
        std::string* getAddress() { return &this->text; }
    };
    InputText inputText;
    class Properties {
    private:
        flags flag = flags_default;
        void initSize(ImVec2 sizze) {
            size.width = (int)sizze.x;
            size.height = (int)sizze.y;
        }
    public:
        Properties(ImVec2 size, flags flag = flags_default) {
            setFlags(flag);
            initSize(size);
        }
        flags getFlags() { return this->flag; }
        void setFlags(flags flag) { this->flag = flag; }
    };
    class Lines {
        public:
        std::string lines[3] = {
            "qwertyuiop",
            "asdfghjkl",
            "zxcvbnm"
        };
        void toCaps(bool caps) {
            for (int i = 0; i < getSize(); i++) {
                std::string* str = &lines[i];
                for (int p = 0; p < lines[i].size(); p++) {
                    char* r = &lines[i][p];
                    if (caps) {
                        *r = toupper(*r);
                    }
                    else {
                        *r = tolower(*r);
                    }
                }
            }
        }
        int getSize() { return sizeof lines / sizeof lines[0]; }
    };
    Lines linez;
    namespace specialChars{
        class Canc {
        public:
            void add(float width=80,float height=80){
                if (ImGui::Button("删除", { width,height })) {
                    std::string res;
                    if (inputText.getText().size() == 0) { return; }
                    for (int i = 0; i < (inputText.getText().size() - 1); i++) {
                        res += inputText.getText()[i];
                    }
                    *inputText.getAddress() = res;
                }
            }
        };
        bool isCaps = false;
        class Caps {
            public:
            void add(float width=80,float height=80){
                if (ImGui::Button(isCaps?"大写":"小写", { width,height})) {
                    isCaps = !isCaps;
                    for (int i = 0; i < linez.getSize(); i++) {
                        std::string* str = &linez.lines[i];
                        for (int p = 0; p < linez.lines[i].size(); p++) {
                            char* r = &linez.lines[i][p];
                            if (isCaps) {
                                *r = toupper(*r);
                            }
                            else {
                                *r = tolower(*r);
                            }
                        }
                    }
                }
            }
        };
        class Space {
            public:
            void add() {
                if (ImGui::Button("空格", { ImGui::GetWindowWidth(), (ImGui::GetWindowHeight() / 10) })) {
                    *inputText.getAddress() += ' ';
                }
            }
        };
    }
    class FidenBoard {
        private:
        Properties *properties;
        specialChars::Canc canc;
        specialChars::Space space;
        specialChars::Caps caps;

        void addKeyword(std::string carattere, float width, float height,bool isSameLine) {
            if (ImGui::Button(carattere.c_str(), {width, height})) {
                *inputText.getAddress() += carattere;
            }
            if(isSameLine)
                ImGui::SameLine();
        }

        void addKeywordSameLine(std::string str, int width=80, int height=80) {
            for (int i = 0; i < str.size(); i++) {
                std::string charTostring(1, str[i]);
                addKeyword(charTostring, width,height,i==str.size()?false:true);
            }
            ImGui::NewLine();
        }

        void addChineseButtons() {

            const char* chineseItems[] = {"辉月", "名刀", "复活", "血魔", "苍穹" ,"炽热"};
            const int itemCount = sizeof(chineseItems)/sizeof(chineseItems[0]);

            float totalWidth = ImGui::GetWindowWidth();
            float buttonWidth = 120.0f;
            float spacing = 10.0f;

            float startX = (totalWidth - (itemCount * buttonWidth) - ((itemCount-1)*spacing)) * 0.5f;
            ImGui::SetCursorPosX(startX);

            for(int i = 0; i < itemCount; ++i) {
                if(ImGui::Button(chineseItems[i], ImVec2(buttonWidth, 80))) {
                    *inputText.getAddress() += chineseItems[i];
                }
                if(i != itemCount-1) ImGui::SameLine(0, spacing);
            }
            ImGui::NewLine();
        }

        public:
        std::string getInputText() {
            return inputText.getText();
        }
        void setInputText(std::string val) {
            inputText.setText(val);
        }
        FidenBoard(ImVec2 size, flags flag = flags_default) {
            properties = new Properties(size, flag);
            switch (flag) {
                case flags_Numbers:
                {
                    float startX = (ImGui::GetWindowWidth() - 3 * 100 + 10) * 0.5f;
                    ImGui::SetCursorPosX(startX);
                    addKeywordSameLine("789");
                    ImGui::SetCursorPosX(startX);
                    addKeywordSameLine("456");
                    ImGui::SetCursorPosX(startX);
                    addKeywordSameLine("123");
                    ImGui::SetCursorPosX(startX);
                    addKeywordSameLine("-0");
                    ImGui::SameLine(200 + 30);
                    canc.add(80);
                }break;

                case flags_Chinese:
                {
                    addChineseButtons();

                }break;

                default:
                {
                    float startX = (ImGui::GetWindowWidth() - 10 * 100 - 20) * 0.5f;
                    ImGui::SetCursorPosX(startX);
                    addKeywordSameLine("1234567890");
                    ImGui::SetCursorPosX(startX);
                    addKeywordSameLine(linez.lines[0]);
                    startX = (ImGui::GetWindowWidth() - 9 * 100 - 20) * 0.5f;
                    ImGui::SetCursorPosX(startX);
                    addKeywordSameLine(linez.lines[1]);
                    startX = (ImGui::GetWindowWidth() - 10 * 100 + 15 - 20) * 0.5f;
                    ImGui::SetCursorPosX(startX);
                    caps.add(120);
                    ImGui::SameLine();
                    addKeywordSameLine(linez.lines[2]);
                    ImGui::SameLine(9 * 100 + 80);
                    canc.add(120);
                }break;
            }
        }
    };
}