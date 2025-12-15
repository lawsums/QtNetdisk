
#include "protocol.h"

PDU *mkPDU(uint uiMsgLen)
{
    uint uiPDULen = sizeof(PDU) + uiMsgLen;
    PDU *pdu = (PDU*)malloc(uiPDULen);
    if (NULL == pdu) {
        exit(EXIT_FAILURE);
    }
    memset(pdu, 0, uiPDULen); // 清空一下

    // 属性初始化
    pdu->uiPDULen = uiPDULen;
    pdu->uiMsgLen = uiMsgLen;
//    pdu->uiMsgType

    return pdu;
}
