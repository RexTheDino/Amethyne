//
//  Heirarchial_Storage.hpp
//  Amethyne
//
//  Created by AnshuDiya on 11/7/26.
//

#pragma once

#include "Symbolic_representation_logic.hpp"
#include "Relations_Header.hpp"

template <typename baseType, std::size_t Extent>
auto spanToVec(std::span<baseType, Extent> providedSpan){ using nonConstBase = std::remove_const_t<baseType>;
    return std::vector<nonConstBase>(providedSpan.begin(), providedSpan.end());
}
/*template <typename baseType, std::size_t Extent>
auto spanToVec(std::span<baseType, Extent> providedSpan) {
    using CleanType = std::remove_const_t<baseType>;
    static_assert(std::is_copy_constructible_v<CleanType>, "Dataset is not copyable!");
    return std::vector<CleanType>(providedSpan.begin(), providedSpan.end());
}*/




struct symbolicVariable{
private:
    std::string programName;//the name assigned by the program to this variable
    SymEngine::RCP<const SymEngine::Basic> expression;//the expression relating it to other variables
public:
    
    class expressionUpdatePasskey{
        friend class Expression_Storage;
        expressionUpdatePasskey() = default;
    };
    
    symbolicVariable(std::string program_name, SymEngine::RCP<const SymEngine::Basic> assigned_expression);
    void modifyExpression(SymEngine::RCP<const SymEngine::Basic> theExpression, expressionUpdatePasskey passkey);
    SymEngine::RCP<const SymEngine::Basic> returnExpression() const;
    std::string returnProgramName() const;
    
};

//contains all the variables in a certain momentum.
struct MomentumStorage{
private:
    std::vector<symbolicVariable> expressions;//expressions tagged with program names of all variables in this momentum
    uint16_t assignedMomentum;
public:
    MomentumStorage(uint16_t momentum);//reserves space for expressions
    MomentumStorage();//initializes with momentum of 0
    void appendSymbolicVariable(symbolicVariable varToAppend);
    const symbolicVariable* returnExpressionOfRequestedVariable(std::string variableName) const;//returns nullptr if variable doesnt exist
    void updateSymbolicVar(std::string symVarName, SymEngine::RCP<const SymEngine::Basic> newExpr, symbolicVariable::expressionUpdatePasskey passkey);
    std::span<const symbolicVariable> returnSpanOfExpressions() const;
    uint16_t returnMomentum() const;
};

class Expression_Storage{
    friend struct trackerTester;
    
    std::vector<MomentumStorage> momenti;//every expression categorized by momentum!!!
    std::vector<MomentumStorage> goals = std::vector<MomentumStorage>(1);//max momentum.
    
    class synth_Stress_Tester{
        
    } stressTest;
    
    void updateSymbolicVar(uint tagOfSym, const SymEngine::RCP<const SymEngine::Basic> updatedExpr);
    
public:
    Expression_Storage();//reserves space for the expressions
    SymEngine::RCP<const SymEngine::Basic> returnMasterExpression();//returns master expression NOT in terms of the underling goals but all the relationships that have been found with respect to the underling goals!!
    
    //for non-synthetic vars simply dont add the dataset parameter
    //momentum is evaluated as time goes on
    std::vector<std::pair<uint, bool>> evalTestDsetsAndAppendSymbolicVars(uint16_t tagOfVar, std::span<Dataset> dSetsRelatedToVar, std::optional<std::vector<std::pair<std::vector<synthVarAddon>, uint>>> addonsAndCorrespondingSynthTags, std::optional<std::vector<std::pair<std::span<float>, uint>>> correspondingSynthDat);
    void appendGoal(uint16_t tagOfGoal);
    uint16_t returnMomentumOfRequestedVariable(std::string variableName);
    std::string returnProgNameOfSymbolicVarOneAboveRequestedMomentum(uint16_t requested_momentum);//if no such variable exists one above the requested momentumr eturns a goal variable
    std::span<const MomentumStorage> returnStoredMomenti() const;//returns all the stored momenti in a non-modifiable span. doesnt return goals tho.
    const SymEngine::RCP<const SymEngine::Basic> returnExprForVar(std::string progNameOfVar) const;//if var does not exist in sotrage yet hrows exception.
    const symbolicVariable* returnSymbolicVariable(std::string progNameOfVar) const;//non modifiable symbolic variable returned. if it doesnt exist throws exception.
};

