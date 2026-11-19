#ifndef __CHAT_STATE_H__
#define __CHAT_STATE_H__

#include <chrono>
#include <deque>
#include <string>

namespace ChatLimits
{
inline constexpr std::size_t MAX_MESSAGES = 8;
} // namespace ChatLimits

struct ChatMessage {
	std::string sender;
	std::string text;
	std::chrono::steady_clock::time_point received_at;
};

// State of the chat.
// Messages received and, if chat is open, the typed line.
class ChatState {
    private:
	std::deque<ChatMessage> history;
	std::string current_line;
	bool opened;
	std::string own_name;

	ChatState(const ChatState &) = delete;
	ChatState &operator=(const ChatState &) = delete;

    public:
	ChatState();

	void add_message(const std::string &sender, const std::string &text);
	const std::deque<ChatMessage> &messages() const;

	/**
	 * @brief Returns the messages received less than max_age ago.
	 */
	std::deque<ChatMessage>
	recent_messages(std::chrono::milliseconds max_age) const;

	const std::string &get_own_name() const;
	void set_own_name(const std::string &name);

	void open();
	void close();
	bool is_open() const;

	void append(const std::string &text);
	void erase_last();
	void clear_line();
	const std::string &current() const;

	~ChatState() = default;
};

#endif // __CHAT_STATE_H__
