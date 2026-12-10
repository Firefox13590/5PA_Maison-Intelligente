
let ws = null;

// ws = new WebSocket("ws://10.92.234.180");


function OpenWebsocket() {
    ws = new WebSocket("ws://10.92.234.180/ws");
    ws.addEventListener("message", GetData);
}
function CloseWebsocket() {
    if (ws !== null) ws.close();
}
/**
 * 
 * @param {HTMLElement} element 
 */
function SendData(element) {
    action = element.dataset.action;
    data = element.dataset.ws;
    console.log(action);
    console.log(data);
    if (ws !== null) ws.send(data);
}
/**
 * 
 * @param {MessageEvent} event 
 */
function GetData(event) {
    console.log("Message reçu du serveur: ", event.data);
}

window.addEventListener("load", OpenWebsocket);
window.addEventListener("unload", CloseWebsocket);