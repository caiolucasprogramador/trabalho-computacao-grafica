#pragma once

#include <string>

// Caminho de uma textura da pasta assets/textures.
//
// O executável pode ser rodado a partir da raiz do projeto ou de dentro de
// build/ (ou build/Debug). Por isso testamos "assets/textures/",
// "../assets/textures/" e "../../assets/textures/" e devolvemos o primeiro
// caminho em que o arquivo existe. Se não achar em nenhum, devolve o primeiro
// (e o ImageTexture mostra o erro com esse nome).
//
// Exemplo: texturePath("bricks.ppm") -> "assets/textures/bricks.ppm"
std::string texturePath(const std::string& fileName);
