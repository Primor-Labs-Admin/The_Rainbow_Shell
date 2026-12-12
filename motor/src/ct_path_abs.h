#ifndef CT_PATH_ABS_H
#define CT_PATH_ABS_H
/* Caminho absoluto, como os trechos de arquivos das extensões exigem (nunca relativo à pasta atual).
 * Linux/macOS: começa com "/". Windows: letra de unidade ("C:/..." como o Godot passa, ou "C:\...") ou rede
 * ("//servidor/..." ou "\\servidor\..."); "/x" sozinho no Windows é relativo à unidade atual e fica recusado. */
#ifdef _WIN32
#define CT_PATH_IS_ABS(p) (((((unsigned char)(p)[0] | 32) >= 'a' && ((unsigned char)(p)[0] | 32) <= 'z') && \
                            (p)[1] == ':' && ((p)[2] == '/' || (p)[2] == '\\')) || \
                           (((p)[0] == '/' || (p)[0] == '\\') && ((p)[1] == '/' || (p)[1] == '\\')))
#else
#define CT_PATH_IS_ABS(p) ((p)[0] == '/')
#endif
#endif
