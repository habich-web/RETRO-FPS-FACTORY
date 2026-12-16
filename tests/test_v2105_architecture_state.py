from pathlib import Path

SRC = (Path(__file__).resolve().parents[1] / 'engine/src/sector_demo.cpp').read_text()
ARCH = SRC[SRC.index('void architecture('):SRC.index('void architecture(')+1800]

def test_architecture_restores_texture_binding_and_enable():
    assert 'struct ArchitectureStateScope' in ARCH
    assert 'glGetIntegerv(GL_TEXTURE_BINDING_2D,&textureBinding)' in ARCH
    assert 'glBindTexture(GL_TEXTURE_2D,static_cast<GLuint>(textureBinding))' in ARCH
    assert 'if(textureEnabled)glEnable(GL_TEXTURE_2D);else glDisable(GL_TEXTURE_2D)' in ARCH

def test_architecture_restores_color_and_line_width():
    assert 'glGetFloatv(GL_CURRENT_COLOR,color)' in ARCH
    assert 'glColor4fv(color)' in ARCH
    assert 'glGetFloatv(GL_LINE_WIDTH,&lineWidth)' in ARCH
    assert 'glLineWidth(lineWidth)' in ARCH

def test_architecture_restores_gothic_mode():
    assert 'struct GothicMasonryScope' in ARCH
    assert 'gothicMasonryRoom=previous' in ARCH
