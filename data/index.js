const tableData = document.getElementsByTagName("td");

let sum = 0;
for (const data of tableData) {
    const val = parseFloat(data.innerText);
    if (!isNaN(val)) {
        sum += val;
    }
}

console.log(sum);
const sumElement = document.getElementById("sum");
sumElement.innerText = sum;
