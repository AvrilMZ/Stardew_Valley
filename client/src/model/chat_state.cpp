#include "chat_state.h"

ChatState::ChatState()
	: opened(false)
{
}

void ChatState::add_message(const std::string &sender, const std::string &text)
{
	history.push_back(ChatMessage{ sender, text });
	if (history.size() > ChatLimits::MAX_MESSAGES)
		history.pop_front();
}

const std::deque<ChatMessage> &ChatState::messages() const
{
	return history;
}

void ChatState::open()
{
	opened = true;
}

void ChatState::close()
{
	opened = false;
	current_line.clear();
}

bool ChatState::is_open() const
{
	return opened;
}

void ChatState::append(const std::string &text)
{
	current_line.append(text);
}

void ChatState::erase_last()
{
	if (!current_line.empty()) {
		current_line.pop_back();
	}
}

const std::string &ChatState::current() const
{
	return current_line;
}

const std::string &ChatState::get_own_name() const
{
	return own_name;
}

void ChatState::set_own_name(const std::string &name)
{
	own_name = name;
}
