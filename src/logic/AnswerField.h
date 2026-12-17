#pragma once
#include <string>
#include <vector>

namespace nm {

// Text buffer behind the answer input box. Pure logic: rendering lives in the
// states. Curses influence it through masking, backspace blocking and the
// per-character "hidden" flags used by Memory Leak.
class AnswerField {
public:
    explicit AnswerField(size_t maxLength = 48) : maxLength_(maxLength) {}

    bool insert(char c);
    bool backspace();          // respects backspaceAllowed
    bool eraseAt(size_t index); // forced erase (Memory Leak)
    void hideAt(size_t index);
    void clear();

    const std::string& text() const { return text_; }
    bool isHidden(size_t i) const { return i < hidden_.size() && hidden_[i]; }
    size_t size() const { return text_.size(); }
    bool empty() const { return text_.empty(); }

    void setMasked(bool m) { masked_ = m; }
    bool masked() const { return masked_; }
    void setBackspaceAllowed(bool b) { backspaceAllowed_ = b; }
    bool backspaceAllowed() const { return backspaceAllowed_; }
    void clearHidden() { hidden_.assign(text_.size(), false); }
    void setMaxLength(size_t n) { maxLength_ = n; }

    // Text as it should be shown (masked chars -> '*', hidden -> '_').
    std::string displayText() const;

private:
    std::string text_;
    std::vector<bool> hidden_;
    size_t maxLength_;
    bool masked_ = false;
    bool backspaceAllowed_ = true;
};

} // namespace nm
