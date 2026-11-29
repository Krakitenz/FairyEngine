#pragma once
#include <glad/gl.h>
#include <stb_truetype.h>
#include <cstdint>
#include <string>
#include <unordered_map>

namespace fairy::ui {

	class Font {
	public:
		static constexpr int AtlasSize = 2048;

		Font(const std::string& path, float pixelHeight);
		~Font();
		Font(const Font&) = delete;
		Font& operator=(const Font&) = delete;

		GLuint texture() const { return m_texture; }
		float pixelHeight() const { return m_pixelHeight; }
		float lineHeight() const { return m_pixelHeight * 1.3f; }
		int atlasSize() const { return AtlasSize; }
		const stbtt_packedchar& glyph(std::uint32_t codePoint) const;
		float glyphAdvance(std::uint32_t codePoint) const;
		float textWidth(const std::string& text) const;

	private:
		GLuint m_texture = 0;
		float m_pixelHeight = 0.0f;
		std::unordered_map<std::uint32_t, stbtt_packedchar> m_glyphs;
	};

}
