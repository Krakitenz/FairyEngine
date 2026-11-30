#include "ui/TextRenderer.h"
#include "ui/Utf8.h"
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <stdexcept>
#include <vector>

namespace fairy::ui {

	TextRenderer::TextRenderer(int width, int height)
		: m_width(width)
		, m_height(height)
		, m_shader("assets/shaders/ui_text.vert", "assets/shaders/ui_text.frag", true)
	{
		glGenVertexArrays(1, &m_vao);
		glGenBuffers(1, &m_vbo);
		glBindVertexArray(m_vao);
		glBindBuffer(GL_ARRAY_BUFFER, m_vbo);
		glBufferData(GL_ARRAY_BUFFER, sizeof(float) * 24, nullptr, GL_DYNAMIC_DRAW);
		glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE,
			4 * sizeof(float), (void*)0);
		glEnableVertexAttribArray(0);
		glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE,
			4 * sizeof(float), (void*)(2 * sizeof(float)));
		glEnableVertexAttribArray(1);
		glBindVertexArray(0);
	}

	void TextRenderer::resize(int width, int height) {
		if (width <= 0 || height <= 0) {
			throw std::invalid_argument("Text renderer dimensions must be positive");
		}
		m_width = width;
		m_height = height;
	}

	TextRenderer::~TextRenderer() {
		if (m_vbo) glDeleteBuffers(1, &m_vbo);
		if (m_vao) glDeleteVertexArrays(1, &m_vao);
	}

	void TextRenderer::begin() {
		glEnable(GL_BLEND);
		glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
		m_shader.bind();
		const glm::mat4 projection = glm::ortho(
			0.0f, static_cast<float>(m_width),
			0.0f, static_cast<float>(m_height));
		m_shader.setMat4("uProj", glm::value_ptr(projection));
	}

	void TextRenderer::draw(const Font& font, const std::string& text,
		float x, float y, float r, float g, float b, float a) {
		float cursorX = x;
		float cursorY = y;
		std::vector<float> vertices;
		const std::vector<detail::Utf8CodePoint> codePoints = detail::decodeUtf8(text);
		vertices.reserve(codePoints.size() * 24);

		for (const detail::Utf8CodePoint& codePoint : codePoints) {
			if (codePoint.value == '\n') {
				cursorX = x;
				cursorY += font.lineHeight();
				continue;
			}
			if (codePoint.value == '\r') {
				continue;
			}
			if (codePoint.value == '\t') {
				cursorX += font.glyphAdvance(' ') * 4.0f;
				continue;
			}
			if (codePoint.value < 32) {
				continue;
			}

			stbtt_aligned_quad quad{};
			stbtt_GetPackedQuad(&font.glyph(codePoint.value), font.atlasSize(),
				font.atlasSize(), 0, &cursorX, &cursorY, &quad, 0);
			vertices.insert(vertices.end(), {
				quad.x0, m_height - quad.y1, quad.s0, quad.t1,
				quad.x1, m_height - quad.y1, quad.s1, quad.t1,
				quad.x1, m_height - quad.y0, quad.s1, quad.t0,
				quad.x0, m_height - quad.y1, quad.s0, quad.t1,
				quad.x1, m_height - quad.y0, quad.s1, quad.t0,
				quad.x0, m_height - quad.y0, quad.s0, quad.t0,
			});
		}
		if (vertices.empty()) {
			return;
		}

		glActiveTexture(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_2D, font.texture());
		glBindVertexArray(m_vao);
		m_shader.setVec4("uColor", r, g, b, a);
		glBindBuffer(GL_ARRAY_BUFFER, m_vbo);
		glBufferData(GL_ARRAY_BUFFER,
			static_cast<GLsizeiptr>(vertices.size() * sizeof(float)),
			vertices.data(), GL_DYNAMIC_DRAW);
		glDrawArrays(GL_TRIANGLES, 0,
			static_cast<GLsizei>(vertices.size() / 4));
		glBindVertexArray(0);
	}

}
