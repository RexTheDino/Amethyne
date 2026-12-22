//
//  Symbolic_representation_logic.cpp
//  Amethyne
//
//  Created by AnshuDiya on 11/5/26.
//

#pragma once

#include "Symbolic_representation_logic.hpp"
#include "Initialization_Data_header.hpp"
#include "Var_Storage.hpp"
#include "Nucleus.hpp"

using namespace SymEngine;

std::string synthetic_parser::varNameReturn(uint16_t tag){
    std::srand(tag);
    char randString[6];
    for (int h = 0; h < 5; h++) {
        randString[h] = char(((float(std::rand())*25.0f)/float(RAND_MAX))+65.0f);
    }
    randString[5] = 0;//null terminated
    std::string returnString(randString);
    if ((Nucleus.coldStorage.returnVarType_givenTag(tag) == variableCategory::action)||(Nucleus.coldStorage.returnVarType_givenTag(tag) == variableCategory::metric)) {
        returnString.insert(0, "~");//PROGRAM NAME OF ACTION AND METRIC VARS HAS A ~ APPENDENDED TO THE FRONT!!!
    }
    return returnString;
}

//fix after implementing transfer manager
SymEngine::RCP<const SymEngine::Basic> synthetic_parser::synthParser(uint16_t tag){
    /*returnExpression.resize(2);
    auto& result = returnExpression[0];
    result = symbol(varNameReturn(tag));
    auto& intermediaryTerm = returnExpression[1];
    morphOps previousOp;//stores the previous op of the last variable
    auto& addonVec = *(coldStorage::synthVarManager::returnOpsForRequestedTag(tag));
    for (int b = 0; b < addonVec.size(); b++) {
        //set intermediary term to expression returned by the addon for the specific indice
        intermediaryTerm = coldStorage::returnExprForReqTag(addonVec[b].returnAddonTag());
        switch (addonVec[0].returnAddonModOp()) {
            case modOps::recp :
                intermediaryTerm = div(integer(1), intermediaryTerm);
                break;
            case modOps::square :
                intermediaryTerm = pow(intermediaryTerm, real_double(2.0f));
                break;
        }
        if(b != 0){
            int previousTermIndex = b-1;//for clarity
            switch (addonVec[previousTermIndex].returnAddonMorphOp()) {
                case morphOps::add :
                    result = add(result, intermediaryTerm);
                    break;
                case morphOps::subtract :
                    result = sub(result, intermediaryTerm);
                    break;
                case morphOps::multiply :
                    result = mul(result, intermediaryTerm);
                    break;
            }
        } else {
            result = intermediaryTerm;
        }
        
    }
    return result;*/
    RCP<const Basic> dummyResult;
    return dummyResult;
}

using namespace SymEngine;

RCP<const Basic> synthetic_parser::synthParser(std::vector<synthVarAddon> synths){
    RCP<const Basic> resultExpr = real_double(0.0);
    for(int count = 0;const auto& derAddon : synths){
        RCP<const Basic> workExpr = symbol(varNameReturn(derAddon.returnTag()));
        switch (derAddon.returnModOp()) {
            case modOps::recp:
                workExpr = div(real_double(1.0), workExpr);
                break;
            case modOps::square:
                workExpr = mul(workExpr, workExpr);
                break;
            case modOps::none:
                break;
            default:
                throw std::runtime_error("Permanent synthetic addon contains an invalid enum value!!!");
                break;
        }
        if(count != 0){
            switch (derAddon.returnMorphOp()) {
                case morphOps::add:
                    workExpr = add(workExpr, resultExpr);
                    break;
                case morphOps::subtract:
                    workExpr = sub(workExpr, resultExpr);
                    break;
                case morphOps::multiply:
                    workExpr = mul(workExpr, resultExpr);
                    break;
                default:
                    throw std::runtime_error("Permanent synthetic addon contains an invalid enum value!");
                    break;
            }
        }
        resultExpr = workExpr;
        count++;
    }
    return resultExpr;
}
