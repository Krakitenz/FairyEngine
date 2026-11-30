#pragma once

#include <cstddef>
#include <string>
#include <vector>

namespace fairy::game::dialogue {

	struct DialogueLine {
		std::string speaker;
		std::string text;
	};

	class DialogueSequence {
	public:
		explicit DialogueSequence(std::vector<DialogueLine> lines);

		static DialogueSequence load(const std::string& path);

		const DialogueLine* current() const noexcept;
		bool advance() noexcept;
		bool finished() const noexcept;
		std::size_t currentIndex() const noexcept { return m_currentIndex; }

	private:
		std::vector<DialogueLine> m_lines;
		std::size_t m_currentIndex = 0;
	};

}