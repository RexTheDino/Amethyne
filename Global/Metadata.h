//
//  Metadata.h
//  Amethyne
//
//  Created by AnshuDiya on 11/3/26.
//

#pragma once

#ifndef ShaderTypes_h
#define ShaderTypes_h

#ifdef __METAL_VERSION__
    #include <metal_stdlib>
    #define SHARED_CONST constant constexpr
    typedef uint32_t UInt32;
#else
    #include <cstdint>
    #define SHARED_CONST inline constexpr
    typedef uint32_t UInt32;
#endif


//TEMPORARY scratchpad to hold data while architecture is being built!!!!
//TEMPORARY scratchpad to hold data while architecture is being built!!!!
//TEMPORARY scratchpad to hold data while architecture is being built!!!!
//TEMPORARY scratchpad to hold data while architecture is being built!!!!
//TEMPORARY scratchpad to hold data while architecture is being built!!!!

//TEMPORARY scratchpad to hold data while architecture is being built!!!!
struct varCreationMetadata{
    //TEMPORARY scratchpad to hold data while architecture is being built!!!!
    
    static SHARED_CONST unsigned short synthChainLimit = 5;//controls the max chain length of complex vars
    static SHARED_CONST unsigned short synthVarBatchLimit = 3000;//the max num of synth vars created in one go
    static SHARED_CONST unsigned short number_of_synth_operators = 3;//add, subtract, multiply
    static SHARED_CONST unsigned short num_mod_ops = 2;
    
    //TEMPORARY scratchpad to hold data while architecture is being built!!!!
    static SHARED_CONST unsigned short num_variables = 10;//tag is to correspond with variable number!!
    //TEMPORARY scratchpad to hold data while architecture is being built!!!!
};

struct RelationConstructionMetadata{
    //TEMPORARY scratchpad to hold data while architecture is being built!!!!
    //MUST BE A MULTIPLE OF 64!
    static SHARED_CONST unsigned short points_per_var = 128;
    static SHARED_CONST unsigned int points_per_var_eqn_construct_calculation_SGELSY = 128;
    //TEMPORARY scratchpad to hold data while architecture is being built!!!!
};

struct BernsteinCalculationMetadata{
    static SHARED_CONST unsigned int maxLengthOfOneMatrix = 65536;//4^8. since max 8 variables in one equation if all of them are cubic then the max size of the matrix is 4^8
    static SHARED_CONST unsigned int maxNumberOfTerms = 512;//for ease of use the max number of terms is set to way more than is actually needed
    static SHARED_CONST unsigned int maxVariables = 8;//currently max variables is still hardcoded to 8 so dont change this and rely on it changing everything
    constexpr SHARED_CONST unsigned int sizeOfCoeffsAndGrevillePtsOutStruct = sizeof(float) * (2 + (2*maxVariables));
};


#endif
