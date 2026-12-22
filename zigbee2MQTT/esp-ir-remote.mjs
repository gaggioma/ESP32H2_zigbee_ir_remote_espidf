import * as m from 'zigbee-herdsman-converters/lib/modernExtend';

export default {
    zigbeeModel: ['esp-ir-remote'],
    model: 'esp-ir-remote',
    vendor: 'Marco Corp.',
    description: 'Automatically generated definition',
    extend: [
        m.deviceEndpoints({"endpoints":{"1":1,"2":2, "3":3, "4":4, "5":5, "6":6, "7":7, "7":7, "8":8, "9":9, "10":10, "11":11, "12":12, "13":13, "14":14}}), 
        m.binary({"name":"RX_IR","label":"Rx IR","cluster":"genBinaryOutput","attribute":"presentValue","reporting":{"min":"MIN","max":"MAX","change":1},"valueOn":["ON",1],"valueOff":["OFF",0],"description":"Receive IR signal","access":"ALL","endpointName":"1"}), 
        m.binary({"name":"POWER_BUTTON","label":"Power button","cluster":"genBinaryOutput","attribute":"presentValue","reporting":{"min":"MIN","max":"MAX","change":1},"valueOn":["ON",1],"valueOff":["OFF",0],"description": "Power button","access":"ALL","endpointName":"2"}),
        m.binary({"name":"VOL_UP","label":"Vol up","cluster":"genBinaryOutput","attribute":"presentValue","reporting":{"min":"MIN","max":"MAX","change":1},"valueOn":["ON",1],"valueOff":["OFF",0],"description": "Vol up", "access":"ALL","endpointName":"3"}),
        m.binary({"name":"VOL_DOWN","label":"Vol down","cluster":"genBinaryOutput","attribute":"presentValue","reporting":{"min":"MIN","max":"MAX","change":1},"valueOn":["ON",1],"valueOff":["OFF",0],"description": "Vol down", "access":"ALL","endpointName":"4"}),
        m.binary({"name":"1","label":"1","cluster":"genBinaryOutput","attribute":"presentValue","reporting":{"min":"MIN","max":"MAX","change":1},"valueOn":["ON",1],"valueOff":["OFF",0],"description": "1", "access":"ALL","endpointName":"5"}),
        m.binary({"name":"2","label":"2","cluster":"genBinaryOutput","attribute":"presentValue","reporting":{"min":"MIN","max":"MAX","change":1},"valueOn":["ON",1],"valueOff":["OFF",0],"description": "2", "access":"ALL","endpointName":"6"}),
        m.binary({"name":"3","label":"3","cluster":"genBinaryOutput","attribute":"presentValue","reporting":{"min":"MIN","max":"MAX","change":1},"valueOn":["ON",1],"valueOff":["OFF",0],"description": "3", "access":"ALL","endpointName":"7"}),
        m.binary({"name":"4","label":"4","cluster":"genBinaryOutput","attribute":"presentValue","reporting":{"min":"MIN","max":"MAX","change":1},"valueOn":["ON",1],"valueOff":["OFF",0],"description": "4", "access":"ALL","endpointName":"8"}),
        m.binary({"name":"5","label":"5","cluster":"genBinaryOutput","attribute":"presentValue","reporting":{"min":"MIN","max":"MAX","change":1},"valueOn":["ON",1],"valueOff":["OFF",0],"description": "5", "access":"ALL","endpointName":"9"}),
        m.binary({"name":"6","label":"6","cluster":"genBinaryOutput","attribute":"presentValue","reporting":{"min":"MIN","max":"MAX","change":1},"valueOn":["ON",1],"valueOff":["OFF",0],"description": "6", "access":"ALL","endpointName":"10"}),
        m.binary({"name":"7","label":"7","cluster":"genBinaryOutput","attribute":"presentValue","reporting":{"min":"MIN","max":"MAX","change":1},"valueOn":["ON",1],"valueOff":["OFF",0],"description": "7", "access":"ALL","endpointName":"11"}),
        m.binary({"name":"8","label":"8","cluster":"genBinaryOutput","attribute":"presentValue","reporting":{"min":"MIN","max":"MAX","change":1},"valueOn":["ON",1],"valueOff":["OFF",0],"description": "8", "access":"ALL","endpointName":"12"}),
        m.binary({"name":"9","label":"9","cluster":"genBinaryOutput","attribute":"presentValue","reporting":{"min":"MIN","max":"MAX","change":1},"valueOn":["ON",1],"valueOff":["OFF",0],"description": "9", "access":"ALL","endpointName":"13"}),
        m.binary({"name":"0","label":"0","cluster":"genBinaryOutput","attribute":"presentValue","reporting":{"min":"MIN","max":"MAX","change":1},"valueOn":["ON",1],"valueOff":["OFF",0],"description": "0", "access":"ALL","endpointName":"14"})
    ],
};
