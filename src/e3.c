#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "e3.h"

// Function to encode an E3 PDU
int e3_encode_E3_PDU(E3_PDU_t *pdu, uint8_t *buffer, size_t *buffer_size) {
    /*
    if (pdu->present == E3_PDU_PR_setupRequest) {
        printf("Encoding setupRequest: ranIdentifier = %ld\n", pdu->choice.setupRequest->ranIdentifier);
        printf("ranFunctionsList count = %d\n", pdu->choice.setupRequest->ranFunctionsList.list.count);
        for (size_t i = 0; i < pdu->choice.setupRequest->ranFunctionsList.list.count; i++) {
            printf("ranFunction[%zu] = %ld\n", i, pdu->choice.setupRequest->ranFunctionsList.list.array[i][0]);
        }
    }
    else if (pdu->present == E3_PDU_PR_indicationMessage) {
        printf("Encoding indicationMessage:\n");
        printf("Message len = %ld\n", pdu->choice.indicationMessage->protocolData.size);
        for (size_t i = 0; i < pdu->choice.indicationMessage->protocolData.size; i++) {
            printf("protocolData[%zu] = %d\n", i, pdu->choice.indicationMessage->protocolData.buf[i]);
        }
    } else {
        printf("Unexpected PDU choice\n");
        return -1;
    }
    */

    asn_enc_rval_t enc_rval = aper_encode_to_buffer(&asn_DEF_E3_PDU, NULL, pdu, buffer, *buffer_size);
    if (enc_rval.encoded == -1) {
        fprintf(stderr, "APER encoding failed for type: %s\n", enc_rval.failed_type ? enc_rval.failed_type->name : "Unknown");
        return -1;
    }

    *buffer_size = enc_rval.encoded;
    return 0;
}

// Function to decode an E3 PDU
E3_PDU_t *e3_decode_E3_PDU(uint8_t *buffer, size_t buffer_size) {
    asn_dec_rval_t dec_rval;

    // Ensure buffer size is reasonable
    if (buffer_size == 0) {
        fprintf(stderr, "Buffer size is 0, nothing to decode.\n");
        return NULL;
    }

    // Initialize PDU structure pointer to NULL
    E3_PDU_t *pdu = NULL;

    // Decode the buffer into the PDU structure
    dec_rval = aper_decode(0, &asn_DEF_E3_PDU, (void **)&pdu, buffer, buffer_size, 0, 0);
    if (dec_rval.code != RC_OK) {
        fprintf(stderr, "APER decoding failed with code %d\n", dec_rval.code);
        ASN_STRUCT_FREE(asn_DEF_E3_PDU, pdu); // Free if partially allocated
        return NULL;
    }

    return pdu;
}

long e3_parse_setup_response(E3_SetupResponse_t *response){
    //printf("Parsing setupResponse: responseCode = %ld\n", response->responseCode);
    /*
    if (response->responseCode == 0)
    {
        printf("Response is positive.\n");
    }
    else if (response->responseCode == 1)
    {
        printf("Response is negative.\n");
    }
    else
    {
        printf("Unknown response code.\n");
    }
    */
    return response->responseCode;
}

// Returns a copy of action data
uint8_t* e3_parse_control_action(E3_ControlAction_t *controlAction, size_t *actionDataSize) {
    //printf("Parsing Control Action\n");
    *actionDataSize = controlAction->actionData.size;
    uint8_t *actionData = (uint8_t *) calloc(*actionDataSize, sizeof(uint8_t));
    for (int i = 0; i < *actionDataSize;i++)
        actionData[i] = controlAction->actionData.buf[i];

    return actionData;
}

// Returns a copy of indication message data
uint8_t* e3_parse_indication_message(E3_IndicationMessage_t *indication, size_t *indicationSize) {
    //printf("Parsing Indication Message\n");
    *indicationSize = indication->protocolData.size;
    uint8_t *indicationData = (uint8_t *) calloc(*indicationSize, sizeof(uint8_t));
    for (int i = 0; i < *indicationSize;i++)
        indicationData[i] = indication->protocolData.buf[i];

    return indicationData;
}

// Function to free control action data
void e3_free_control_action(uint8_t *data) {
    free(data);
}

// Function to free indication message data
void e3_free_indication_message(uint8_t *data) {
    free(data);
}

// Function to create an E3 Setup Request PDU
E3_PDU_t* e3_create_setup_request(long ranIdentifier, long *ranFunctions, size_t ranFunctionsCount) {
    if (ranIdentifier < 0 || ranIdentifier > 15) {
        fprintf(stderr, "Invalid ranIdentifier: must be in range 0 to 15\n");
        return NULL;
    }

    E3_PDU_t *pdu = malloc(sizeof(E3_PDU_t));
    if (!pdu) {
        fprintf(stderr, "Failed to allocate memory for E3_PDU_t\n");
        return NULL;
    }

    memset(pdu, 0, sizeof(E3_PDU_t));
    pdu->present = E3_PDU_PR_setupRequest;

    pdu->choice.setupRequest = calloc(1, sizeof(E3_SetupRequest_t));
    if (!pdu->choice.setupRequest) {
        fprintf(stderr, "Failed to allocate memory for E3_SetupRequest_t\n");
        free(pdu);
        return NULL;
    }

    pdu->choice.setupRequest->ranIdentifier = ranIdentifier;

    pdu->choice.setupRequest->ranFunctionsList.list.count = ranFunctionsCount;
    pdu->choice.setupRequest->ranFunctionsList.list.size = ranFunctionsCount * sizeof(long);
    pdu->choice.setupRequest->ranFunctionsList.list.array = malloc(pdu->choice.setupRequest->ranFunctionsList.list.size);

    if (!pdu->choice.setupRequest->ranFunctionsList.list.array) {
        fprintf(stderr, "Failed to allocate memory for ranFunctionsList array\n");
        free(pdu->choice.setupRequest);
        free(pdu);
        return NULL;
    }

    for (size_t i = 0; i < ranFunctionsCount; i++) {
        pdu->choice.setupRequest->ranFunctionsList.list.array[i] = malloc(sizeof(long *));
        pdu->choice.setupRequest->ranFunctionsList.list.array[i][0] = ranFunctions[i];
    }

    return pdu;
}

// Function to create an E3 Indication Message
E3_PDU_t* e3_create_indication_message(const uint8_t *payload, size_t payload_length) {
    E3_PDU_t *pdu = malloc(sizeof(E3_PDU_t));
    if (!pdu) {
        printf("Failed to allocate memory for E3_PDU\n");
        return NULL;
    }

    memset(pdu, 0, sizeof(E3_PDU_t));
    pdu->present = E3_PDU_PR_indicationMessage;
    pdu->choice.indicationMessage = calloc(1, sizeof(E3_IndicationMessage_t));
    if (!pdu->choice.indicationMessage) {
        printf("Failed to allocate memory for E3_IndicationMessage_t\n");
        free(pdu);
        return NULL;
    }

    pdu->choice.indicationMessage->protocolData.buf = malloc(payload_length);
    if (!pdu->choice.indicationMessage->protocolData.buf) {
        printf("Failed to allocate memory for protocolData\n");
        free(pdu->choice.indicationMessage);
        free(pdu);
        return NULL;
    }
    memcpy(pdu->choice.indicationMessage->protocolData.buf, payload, payload_length);
    pdu->choice.indicationMessage->protocolData.size = payload_length;

    return pdu;
}

// Function to create an E3 Control Action
E3_PDU_t* e3_create_control_action(const uint8_t *payload, size_t payload_length) {
    E3_PDU_t *pdu = malloc(sizeof(E3_PDU_t));
    if (!pdu) {
        printf("Failed to allocate memory for E3_PDU\n");
        return NULL;
    }

    memset(pdu, 0, sizeof(E3_PDU_t));
    pdu->present = E3_PDU_PR_controlAction;
    pdu->choice.controlAction = calloc(1, sizeof(E3_ControlAction_t));
    if (!pdu->choice.controlAction) {
        printf("Failed to allocate memory for E3_ControlAction_t\n");
        free(pdu);
        return NULL;
    }

    pdu->choice.controlAction->actionData.buf = malloc(payload_length);
    if (!pdu->choice.controlAction->actionData.buf) {
        printf("Failed to allocate memory for actionData\n");
        free(pdu->choice.controlAction);
        free(pdu);
        return NULL;
    }

    memcpy(pdu->choice.controlAction->actionData.buf, payload, payload_length);
    pdu->choice.controlAction->actionData.size = payload_length;

    return pdu;
}

// Function to free an E3 PDU
void e3_free_E3_PDU(E3_PDU_t *pdu) {
    ASN_STRUCT_FREE(asn_DEF_E3_PDU, pdu);
}
