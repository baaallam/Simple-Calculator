#include <FL/Fl.H>
#include <FL/Fl_Window.H>
#include <FL/Fl_Button.H>
#include <FL/Fl_Output.H>
#include <cstdio>
#include <string>
#include <cstdlib>
#include <cmath>

class Calculator : public Fl_Window {
  Fl_Output* display;
  std::string current = "0";
  double stored = 0.0;
  char pendingOp = 0;         // '+', '-', '*', '/'
  bool justEvaluated = false; // if last action was '='

  static std::string trimTrailingZeros(double x) {
    char buf[64];
    std::snprintf(buf, sizeof(buf), "%.12g", x);
    return std::string(buf);
  }

  void update() { display->value(current.c_str()); }

  static double compute(double a, double b, char op, bool& ok) {
    ok = true;
    switch (op) {
      case '+': return a + b;
      case '-': return a - b;
      case '*': return a * b;
      case '/':
        if (b == 0.0) { ok = false; return 0.0; }
        return a / b;
      default:  return b; // no pending op
    }
  }

  void pushDigit(const char* lab) {
    if (justEvaluated) { current = "0"; justEvaluated = false; }
    if (current == "0") current.clear();
    current += lab;
    update();
  }

  void pushDot() {
    if (justEvaluated) { current = "0"; justEvaluated = false; }
    if (current.find('.') == std::string::npos) {
      if (current.empty()) current = "0";
      current += ".";
      update();
    }
  }

  void clearAll() {
    current = "0"; stored = 0.0; pendingOp = 0; justEvaluated = false; update();
  }

  void backspace() {
    if (justEvaluated) return;
    if (!current.empty()) current.pop_back();
    if (current.empty() || current == "-") current = "0";
    update();
  }

  void setOp(char op) {
    bool ok;
    double cur = std::strtod(current.c_str(), nullptr);
    if (pendingOp == 0) {
      stored = cur;
    } else {
      stored = compute(stored, cur, pendingOp, ok);
      if (!ok) { current = "Error"; pendingOp = 0; update(); return; }
    }
    pendingOp = op;
    current = "0";
    update();
  }

  void equals() {
    bool ok;
    double cur = std::strtod(current.c_str(), nullptr);
    double res = compute(stored, cur, pendingOp, ok);
    if (!ok) {
      current = "Error";
    } else {
      current = trimTrailingZeros(res);
      stored = res;
    }
    pendingOp = 0;
    justEvaluated = true;
    update();
  }

  static void onClick(Fl_Widget* w, void* userdata) {
    auto* self = static_cast<Calculator*>(userdata);
    const char* lab = w->label();
    if (!lab || !*lab) return;

    if ((lab[0] >= '0' && lab[0] <= '9') && lab[1] == '\0') { self->pushDigit(lab); return; }
    if (lab[0] == '.' && lab[1] == '\0') { self->pushDot(); return; }

    if (lab[0] == '+' || lab[0] == '-') { self->setOp(lab[0]); return; }
    if (lab[0] == '*') { self->setOp('*'); return; }
    if (lab[0] == '/') { self->setOp('/'); return; }

    if (lab[0] == '=' && lab[1] == '\0') { self->equals(); return; }
    if (lab[0] == 'C' && lab[1] == '\0') { self->clearAll(); return; }
    if ((unsigned char)lab[0] == 0xE2) { // unicode arrow "←"
      self->backspace(); return;
    }
  }

public:
  Calculator(int W=300, int H=400, const char* title="FLTK Calculator") : Fl_Window(W, H, title) {
    begin();
    display = new Fl_Output(10, 10, W - 20, 60);
    display->textfont(FL_COURIER);
    display->textsize(24);
    display->value(current.c_str());

    const char* keys[6][4] = {
      {"C","←","/","*"},
      {"7","8","9","-"},
      {"4","5","6","+"},
      {"1","2","3","="},
      {"0",".", "", ""},   // we’ll stretch 0 and . in the last row
      {"", "", "", ""}     // padding row (not used)
    };

    int top = 80;
    int rows = 5, cols = 4;
    int gap = 10;
    int bw = (W - (cols + 1) * gap) / cols;
    int bh = (H - top - (rows + 1) * gap) / rows;

    for (int r = 0; r < rows; ++r) {
      for (int c = 0; c < cols; ++c) {
        const char* lab = keys[r][c];
        if (lab == nullptr || lab[0] == '\0') continue;

        int x = gap + c * (bw + gap);
        int y = top + r * (bh + gap);
        int w = bw;
        int h = bh;

        // widen "0" button
        if (r == 4 && c == 0) w = bw * 2 + gap;
        if (r == 4 && c == 1) x = gap + (bw + gap) * 2;

        auto* b = new Fl_Button(x, y, w, h, lab);
        b->labelfont(FL_HELVETICA_BOLD);
        b->labelsize(18);
        b->callback(onClick, this);
      }
    }
    end();
    resizable(this);
  }
};

int main() {
  Calculator calc(320, 420, "Simple Calculator");
  calc.show();
  return Fl::run();
}
