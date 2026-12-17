#include "logic/AnswerField.h"

namespace nm {

bool AnswerField::insert(char c) {
    if (c < 32 || c > 126 || c == ' ') return false;
    if (text_.size() >= maxLength_) return false;
    text_.push_back(c);
    hidden_.push_back(false);
    return true;
}

bool AnswerField::backspace() {
    if (!backspaceAllowed_ || text_.empty()) return false;
    text_.pop_back();
    hidden_.pop_back();
    return true;
}

bool AnswerField::eraseAt(size_t index) {
    if (index >= text_.size()) return false;
    text_.erase(text_.begin() + static_cast<long>(index));
    hidden_.erase(hidden_.begin() + static_cast<long>(index));
    return true;
}

void AnswerField::hideAt(size_t index) {
    if (index < hidden_.size()) hidden_[index] = true;
}

void AnswerField::clear() {
    text_.clear();
    hidden_.clear();
}

std::string AnswerField::displayText() const {
    std::string s;
    s.reserve(text_.size());
    for (size_t i = 0; i < text_.size(); ++i) {
        if (masked_) s += '*';
        else if (isHidden(i)) s += '_';
        else s += text_[i];
    }
    return s;
}

} // namespace nm
