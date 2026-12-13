/**
 * @type {WebSocket | undefined}
 */
let ws;

// ws = new WebSocket("ws://10.92.234.180");


function OpenWebsocket() {
    let adresse = '';
    console.log(window.location);
    adresse = window.location.hostname;
    // ws = new WebSocket("ws://10.92.234.180/ws");
    ws = new WebSocket(`ws://${adresse}/ws`);
    ws.addEventListener("message", GetData);
}
function CloseWebsocket() {
    ws?.close();
}
/**
 * 
 * @param {HTMLElement} element 
 */
function SendData(element) {
    data = element.dataset.ws;
    // console.log(data);
    ws?.send(data);
    element.classList.toggle("active");
}
/**
 * 
 * @param {MessageEvent} event 
 */
function GetData(event) {
    // console.log("Message reçu du serveur: ", event.data);
    /**
     * @type {string[]}
     */
    const donnees = event.data.split(";");
    donnees.forEach((el) => {
        if (el.trim() !== "") {
            const [cle, valeur] = el.split(":");
            const targetElement = document.querySelector(`section[data-ws='${cle}']`);
            if (valeur === "1") targetElement.classList.add("active");
            else targetElement.classList.remove("active");
        }
    });
}

window.addEventListener("load", OpenWebsocket);
window.addEventListener("unload", CloseWebsocket);