#ifndef E3_H
#define E3_H

#ifdef __cplusplus
extern "C" {
#endif

#include <E3-PDU.h>
#include <E3-SetupRequest.h>
#include <E3-SetupResponse.h>
#include <E3-ControlAction.h>
#include <E3-IndicationMessage.h>

int e3_encode_E3_PDU(E3_PDU_t *pdu, uint8_t *buffer, size_t *buffer_size);
E3_PDU_t *e3_decode_E3_PDU(uint8_t *buffer, size_t buffer_size);

long e3_parse_setup_response(E3_SetupResponse_t *response);
uint8_t* e3_parse_control_action(E3_ControlAction_t *controlAction, size_t *actionDataSize);
uint8_t* e3_parse_indication_message(E3_IndicationMessage_t *indication, size_t *indicationSize);

E3_PDU_t* e3_create_setup_request(long ranIdentifier, long *ranFunctions, size_t ranFunctionsCount);
E3_PDU_t* e3_create_indication_message(const uint8_t *payload, size_t payload_length);
E3_PDU_t* e3_create_control_action(const uint8_t *payload, size_t payload_length);

void e3_free_control_action(uint8_t *data);
void e3_free_indication_message(uint8_t *data);

void e3_free_E3_PDU(E3_PDU_t *pdu);

#ifdef __cplusplus
}
#endif

#endif