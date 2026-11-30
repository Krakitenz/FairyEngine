#pragma once

#include <cstddef>
#include <cstdint>
#include <string_view>
#include <vector>

namespace fairy::ui::detail {

	struct Utf8CodePoint {
		std::uint32_t value;
		std::size_t offset;
		std::size_t length;
	};

	inline std::vector<Utf8CodePoint> decodeUtf8(std::string_view text) {
		std::vector<Utf8CodePoint> codePoints;
		codePoints.reserve(text.size());

		for (std::size_t offset = 0; offset < text.size();) {
			const auto first = static_cast<unsigned char>(text[offset]);
			std::uint32_t value = 0;
			std::uint32_t minimumValue = 0;
			std::size_t length = 0;

			if (first < 0x80) {
				value = first;
				length = 1;
			}
			else if ((first & 0xE0) == 0xC0) {
				value = first & 0x1F;
				minimumValue = 0x80;
				length = 2;
			}
			else if ((first & 0xF0) == 0xE0) {
				value = first & 0x0F;
				minimumValue = 0x800;
				length = 3;
			}
			else if ((first & 0xF8) == 0xF0) {
				value = first & 0x07;
				minimumValue = 0x10000;
				length = 4;
			}
			else {
				codePoints.push_back({ 0xFFFD, offset, 1 });
				++offset;
				continue;
			}

			bool valid = offset + length <= text.size();
			if (valid) {
				for (std::size_t index = 1; index < length; ++index) {
					const auto continuation = static_cast<unsigned char>(text[offset + index]);
					if ((continuation & 0xC0) != 0x80) {
						valid = false;
						break;
					}
					value = (value << 6) | (continuation & 0x3F);
				}
			}
			if (valid && (value < minimumValue || value > 0x10FFFF
				|| (value >= 0xD800 && value <= 0xDFFF))) {
				valid = false;
			}

			if (!valid) {
				codePoints.push_back({ 0xFFFD, offset, 1 });
				++offset;
				continue;
			}

			codePoints.push_back({ value, offset, length });
			offset += length;
		}

		return codePoints;
	}

}