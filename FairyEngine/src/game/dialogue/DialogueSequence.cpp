#include "game/dialogue/DialogueSequence.h"
#include <cctype>
#include <fstream>
#include <stdexcept>
#include <utility>

namespace fairy::game::dialogue {
	namespace {
		std::string trim(const std::string& value) {
			std::size_t first = 0;
			while (first < value.size()
				&& std::isspace(static_cast<unsigned char>(value[first]))) {
				++first;
			}

			std::size_t last = value.size();
			while (last > first
				&& std::isspace(static_cast<unsigned char>(value[last - 1]))) {
				--last;
			}
			return value.substr(first, last - first);
		}
	}

	DialogueSequence::DialogueSequence(std::vector<DialogueLine> lines)
		: m_lines(std::move(lines)) {
		if (m_lines.empty()) {
			throw std::invalid_argument("Dialogue sequence cannot be empty");
		}
		for (const DialogueLine& line : m_lines) {
			if (line.text.empty()) {
				throw std::invalid_argument("Dialogue text cannot be empty");
			}
		}
	}

	DialogueSequence DialogueSequence::load(const std::string& path) {
		std::ifstream file(path, std::ios::binary);
		if (!file) {
			throw std::runtime_error("Cannot open dialogue script: " + path);
		}

		std::vector<DialogueLine> lines;
		std::string sourceLine;
		std::size_t lineNumber = 0;
		while (std::getline(file, sourceLine)) {
			++lineNumber;
			if (lineNumber == 1 && sourceLine.compare(0, 3, "\xEF\xBB\xBF") == 0) {
				sourceLine.erase(0, 3);
			}
			sourceLine = trim(sourceLine);
			if (sourceLine.empty() || sourceLine.front() == '#') {
				continue;
			}

			const std::size_t separator = sourceLine.find('|');
			if (separator == std::string::npos) {
				throw std::runtime_error(path + ":" + std::to_string(lineNumber)
					+ ": expected speaker|text");
			}

			DialogueLine line{
				trim(sourceLine.substr(0, separator)),
				trim(sourceLine.substr(separator + 1))
			};
			if (line.text.empty()) {
				throw std::runtime_error(path + ":" + std::to_string(lineNumber)
					+ ": dialogue text cannot be empty");
			}
			lines.push_back(std::move(line));
		}
		if (file.bad()) {
			throw std::runtime_error("Failed while reading dialogue script: " + path);
		}
		if (lines.empty()) {
			throw std::runtime_error("Dialogue script contains no lines: " + path);
		}

		return DialogueSequence(std::move(lines));
	}

	const DialogueLine* DialogueSequence::current() const noexcept {
		return finished() ? nullptr : &m_lines[m_currentIndex];
	}

	bool DialogueSequence::advance() noexcept {
		if (finished()) {
			return false;
		}
		++m_currentIndex;
		return !finished();
	}

	bool DialogueSequence::finished() const noexcept {
		return m_currentIndex >= m_lines.size();
	}

}