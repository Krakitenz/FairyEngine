#include "ui/Font.h"
#include "ui/Utf8.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace fairy::ui {
	namespace {
		struct PendingGlyph {
			std::uint32_t codePoint;
			bool useFallbackFont;
		};

		bool loadFontBytes(const std::string& path, std::vector<unsigned char>& bytes,
			std::string& error) {
			std::ifstream file(path, std::ios::binary | std::ios::ate);
			if (!file) {
				error = "Cannot open font: " + path;
				return false;
			}

			const std::streamsize size = file.tellg();
			if (size <= 0) {
				error = "Font is empty or unreadable: " + path;
				return false;
			}

			bytes.resize(static_cast<std::size_t>(size));
			file.seekg(0, std::ios::beg);
			if (!file.read(reinterpret_cast<char*>(bytes.data()), size)) {
				error = "Cannot read font: " + path;
				bytes.clear();
				return false;
			}
			return true;
		}

		bool initializeFont(const std::vector<unsigned char>& bytes,
			stbtt_fontinfo& info) {
			if (bytes.empty()) {
				return false;
			}
			const int offset = stbtt_GetFontOffsetForIndex(bytes.data(), 0);
			return offset >= 0 && stbtt_InitFont(&info, bytes.data(), offset) != 0;
		}

		std::vector<std::string> fallbackFontPaths() {
			char* windowsDirectory = nullptr;
			std::size_t directoryLength = 0;
			const int environmentStatus = _dupenv_s(&windowsDirectory,
				&directoryLength, "WINDIR");
			const std::string root = environmentStatus == 0
				&& windowsDirectory && *windowsDirectory
				? windowsDirectory : "C:\\Windows";
			std::free(windowsDirectory);
			return {
				root + "\\Fonts\\arial.ttf",
				root + "\\Fonts\\segoeui.ttf",
				root + "\\Fonts\\tahoma.ttf"
			};
		}

		std::vector<std::uint32_t> supportedCodePoints() {
			std::vector<std::uint32_t> codePoints;
			for (std::uint32_t codePoint = 32; codePoint <= 126; ++codePoint) {
				codePoints.push_back(codePoint);
			}
			for (std::uint32_t codePoint = 0xA0; codePoint <= 0xFF; ++codePoint) {
				codePoints.push_back(codePoint);
			}
			for (std::uint32_t codePoint = 0x400; codePoint <= 0x4FF; ++codePoint) {
				codePoints.push_back(codePoint);
			}
			for (std::uint32_t codePoint = 0x2000; codePoint <= 0x206F; ++codePoint) {
				codePoints.push_back(codePoint);
			}
			codePoints.push_back(0xFFFD);
			return codePoints;
		}

		class PackingContext final {
		public:
			PackingContext(unsigned char* bitmap, int width, int height) {
				if (!stbtt_PackBegin(&m_context, bitmap, width, height, 0, 1, nullptr)) {
					throw std::runtime_error("Could not initialize the font atlas packer");
				}
				m_initialized = true;
			}

			~PackingContext() {
				if (m_initialized) {
					stbtt_PackEnd(&m_context);
				}
			}

			stbtt_pack_context* get() { return &m_context; }

		private:
			stbtt_pack_context m_context{};
			bool m_initialized = false;
		};
	}

	Font::Font(const std::string& path, float pixelHeight)
		: m_pixelHeight(pixelHeight)
	{
		if (!std::isfinite(pixelHeight) || pixelHeight <= 0.0f) {
			throw std::invalid_argument("Font pixel height must be positive and finite");
		}

		std::vector<unsigned char> primaryBytes;
		std::string primaryError;
		const bool primaryRead = loadFontBytes(path, primaryBytes, primaryError);
		stbtt_fontinfo primaryInfo{};
		const bool primaryValid = primaryRead && initializeFont(primaryBytes, primaryInfo);
		if (primaryRead && !primaryValid) {
			primaryError = "Invalid font data: " + path;
		}

		std::vector<unsigned char> fallbackBytes;
		std::string fallbackErrors;
		for (const std::string& fallbackPath : fallbackFontPaths()) {
			std::vector<unsigned char> candidateBytes;
			std::string candidateError;
			if (!loadFontBytes(fallbackPath, candidateBytes, candidateError)) {
				if (!fallbackErrors.empty()) fallbackErrors += "; ";
				fallbackErrors += candidateError;
				continue;
			}

			stbtt_fontinfo candidateInfo{};
			if (!initializeFont(candidateBytes, candidateInfo)) {
				if (!fallbackErrors.empty()) fallbackErrors += "; ";
				fallbackErrors += "Invalid font data: " + fallbackPath;
				continue;
			}

			fallbackBytes = std::move(candidateBytes);
			break;
		}

		stbtt_fontinfo fallbackInfo{};
		const bool fallbackValid = !fallbackBytes.empty()
			&& initializeFont(fallbackBytes, fallbackInfo);
		if (!primaryValid && !fallbackValid) {
			throw std::runtime_error("Cannot load the primary font ('" + path
				+ "': " + primaryError + ") or a Windows fallback font ("
				+ fallbackErrors + ")");
		}

		std::vector<PendingGlyph> pendingGlyphs;
		for (const std::uint32_t codePoint : supportedCodePoints()) {
			if (primaryValid
				&& stbtt_FindGlyphIndex(&primaryInfo, static_cast<int>(codePoint)) != 0) {
				pendingGlyphs.push_back({ codePoint, false });
			}
			else if (fallbackValid
				&& stbtt_FindGlyphIndex(&fallbackInfo, static_cast<int>(codePoint)) != 0) {
				pendingGlyphs.push_back({ codePoint, true });
			}
		}

		std::vector<unsigned char> bitmap(static_cast<std::size_t>(AtlasSize) * AtlasSize);
		PackingContext packing(bitmap.data(), AtlasSize, AtlasSize);
		stbtt_PackSetOversampling(packing.get(), 2, 2);
		stbtt_PackSetSkipMissingCodepoints(packing.get(), 1);
		m_glyphs.reserve(pendingGlyphs.size());

		for (std::size_t begin = 0; begin < pendingGlyphs.size();) {
			std::size_t end = begin + 1;
			while (end < pendingGlyphs.size()
				&& pendingGlyphs[end].useFallbackFont == pendingGlyphs[begin].useFallbackFont
				&& pendingGlyphs[end].codePoint == pendingGlyphs[end - 1].codePoint + 1) {
				++end;
			}

			std::vector<stbtt_packedchar> packed(end - begin);
			const bool useFallback = pendingGlyphs[begin].useFallbackFont;
			const std::vector<unsigned char>& fontBytes = useFallback
				? fallbackBytes : primaryBytes;
			if (!stbtt_PackFontRange(packing.get(), fontBytes.data(), 0, pixelHeight,
				static_cast<int>(pendingGlyphs[begin].codePoint),
				static_cast<int>(end - begin), packed.data())) {
				throw std::runtime_error("Could not pack glyphs for font: " + path);
			}

			for (std::size_t index = begin; index < end; ++index) {
				m_glyphs.emplace(pendingGlyphs[index].codePoint, packed[index - begin]);
			}
			begin = end;
		}

		if (m_glyphs.find('?') == m_glyphs.end()) {
			throw std::runtime_error("The selected fonts do not provide a replacement glyph");
		}

		glGenTextures(1, &m_texture);
		if (!m_texture) {
			throw std::runtime_error("Could not allocate the font atlas texture");
		}
		GLint previousUnpackAlignment = 4;
		glGetIntegerv(GL_UNPACK_ALIGNMENT, &previousUnpackAlignment);
		glBindTexture(GL_TEXTURE_2D, m_texture);
		glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
		glTexImage2D(GL_TEXTURE_2D, 0, GL_R8, AtlasSize, AtlasSize, 0,
			GL_RED, GL_UNSIGNED_BYTE, bitmap.data());
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
		glBindTexture(GL_TEXTURE_2D, 0);
		glPixelStorei(GL_UNPACK_ALIGNMENT, previousUnpackAlignment);
	}

	Font::~Font() {
		if (m_texture) {
			glDeleteTextures(1, &m_texture);
		}
	}

	const stbtt_packedchar& Font::glyph(std::uint32_t codePoint) const {
		auto found = m_glyphs.find(codePoint);
		if (found != m_glyphs.end()) {
			return found->second;
		}

		found = m_glyphs.find(0xFFFD);
		if (found != m_glyphs.end()) {
			return found->second;
		}
		return m_glyphs.at('?');
	}

	float Font::glyphAdvance(std::uint32_t codePoint) const {
		return glyph(codePoint).xadvance;
	}

	float Font::textWidth(const std::string& text) const {
		float width = 0.0f;
		float maximumWidth = 0.0f;
		const float tabWidth = glyphAdvance(' ') * 4.0f;
		for (const detail::Utf8CodePoint& codePoint : detail::decodeUtf8(text)) {
			if (codePoint.value == '\n') {
				maximumWidth = std::max(maximumWidth, width);
				width = 0.0f;
			}
			else if (codePoint.value == '\t') {
				width += tabWidth;
			}
			else if (codePoint.value != '\r') {
				width += glyphAdvance(codePoint.value);
			}
		}
		return std::max(maximumWidth, width);
	}

}
