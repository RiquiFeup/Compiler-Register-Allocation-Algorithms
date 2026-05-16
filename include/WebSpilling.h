#ifndef WEBSPILLING_H
#define WEBSPILLING_H

#include "DataTypes.h"
#include <vector>

/**
 * @brief Algoritmo de alocação de registos com Spilling (T2.2).
 */
class WebSpilling
{
public:
    /**
     * @brief Executa a coloração gulosa com web spilling (até maxSpills webs).
     *
     * @param currentWebs   Vector de webs construído por WebBuilder::buildWebs().
     *                      Passado por valor para não modificar os webs originais do caller.
     * @param numRegisters  Número de registos físicos disponíveis (K).
     * @param maxSpills     Número máximo de spills permitidos (s).
     * @return              O resultado final da alocação.
     */
    static AllocationResult allocateWithSpilling(std::vector<Web> currentWebs, int numRegisters, int maxSpills);
};

#endif // WEBSPILLING_H
