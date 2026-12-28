console.log("Hello ESP 32!");


const message = document.getElementById("message");
const temp2 = document.getElementById("temp2");
const temp3 = document.getElementById("temp3");
const pressure2= document.getElementById("pressure2");
const pressure3 = document.getElementById("pressure3");

const dashboard = document.getElementById("dashboard");
const controls = document.getElementById("controls");

dashboard.addEventListener("click", function() {
    fetch(ESP32 + "/index")
});

controls.addEventListener("click", function() {
    fetch(ESP32 + "/controls")
});

if (message) {
    document.getElementById("message").textContent = "JS is running!";
}

const ESP32_ = "http://192.168.10.1";
const ESP32 = "http://172.20.10.4";

function updateSensor()
{
    fetch(ESP32 + "/seltzer-sensors")
    .then(response => response.json())
    .then(data => {
        console.log(data);

        document.getElementById("message").textContent = "JS is running!";
        document.getElementById("temp2").textContent = Number(data.TIC_02_01).toFixed(2);
        document.getElementById("temp3").textContent = Number(data.TIT_03_01).toFixed(2);
        document.getElementById("pressure2").textContent = Number(data.PIC_02_01).toFixed(2);
        document.getElementById("pressure3").textContent = Number(data.PIC_03_01).toFixed(2);


    })
    .catch(error => {
            console.error("SELTZER fetch error:", error);
            if (message) {
            document.getElementById("message").textContent =
                "Error fetching ESP32";
            }
        }); 
};

function updateSensor_()
{
    fetch(ESP32_ + "/seltzer-sensors")
    .then(response => response.json())
    .then(data => {
        console.log(data);

        document.getElementById("message").textContent = "JS is running!";
        document.getElementById("temp2").textContent = Number(data.TIC_02_01).toFixed(2);
        document.getElementById("temp3").textContent = Number(data.TIT_03_01).toFixed(2);
        document.getElementById("pressure2").textContent = Number(data.PIC_02_01).toFixed(2);
        document.getElementById("pressure3").textContent = Number(data.PIC_03_01).toFixed(2);

    })
    .catch(error => {
            console.error("SELTZER fetch error:", error);
            if (message) {
            document.getElementById("message").textContent =
                "Error fetching ESP32";
            }
        }); 
};

if (fetch(ESP32 + "/seltzer-sensors"))
{
    setInterval(updateSensor, 1000);
} else
{
    setInterval(updateSensor_, 1000);
}
