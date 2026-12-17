
const labels = [
  "ON TRACK",
  "NEEDS SUPPORT",
  "HIGH SUPPORT PRIORITY"
];

let allStudents = [];

function escapeHtml(value) {
  return String(value).replace(/[&<>"']/g, ch => ({
    "&": "&amp;",
    "<": "&lt;",
    ">": "&gt;",
    '"': "&quot;",
    "'": "&#39;"
  }[ch]));
}

function categoryBadge(category) {
  const index = typeof category === "number"
    ? category
    : labels.indexOf(category);

  const cls = index === 0 ? "on" : index === 1 ? "needs" : "high";
  const label = labels[index] || "UNKNOWN";

  return `<span class="category ${cls}">${label}</span>`;
}

function average(items, key) {
  return items.length
    ? items.reduce((sum, s) => sum + Number(s[key]), 0) / items.length
    : null;
}

function renderModel(model) {
  const modelElement = document.getElementById("modelInfo");

  if (!modelElement) return;

  modelElement.innerHTML = `
    <div class="model-item">
      <span>Algorithm</span>
      <strong>${escapeHtml(model.algorithm)}</strong>
    </div>

    <div class="model-item">
      <span>Selected K</span>
      <strong>${model.selectedK}</strong>
    </div>

    <div class="model-item">
      <span>Training records</span>
      <strong>${model.trainingRecords}</strong>
    </div>

    <div class="model-item">
      <span>Fit records</span>
      <strong>${model.fitRecords}</strong>
    </div>

    <div class="model-item">
      <span>Validation records</span>
      <strong>${model.validationRecords}</strong>
    </div>

    <div class="model-item">
      <span>Training data</span>
      <strong>${escapeHtml(model.trainingData)}</strong>
    </div>

    <div class="model-item">
      <span>Feature weights</span>
      <strong>
        Attendance: ${model.featureWeights.attendance},
        Marks: ${model.featureWeights.marks},
        Assignments: ${model.featureWeights.assignments},
        Study hours: ${model.featureWeights.studyHours}
      </strong>
    </div>
  `;
}


function renderEvaluation(evaluation) {
  if (!evaluation) return;

  const percent = value => `${Number(value).toFixed(2)}%`;

  document.getElementById("modelAccuracy").textContent = percent(evaluation.accuracy);
  document.getElementById("modelPrecision").textContent = percent(evaluation.macroPrecision);
  document.getElementById("modelRecall").textContent = percent(evaluation.macroRecall);
  document.getElementById("modelF1").textContent = percent(evaluation.macroF1);

  document.getElementById("evaluationSummary").textContent =
    `${evaluation.correct} correct and ${evaluation.incorrect} incorrect predictions out of ${evaluation.testRecords} test records.`;

  const categories = [
    "ON TRACK",
    "NEEDS SUPPORT",
    "HIGH SUPPORT PRIORITY"
  ];

  document.getElementById("confusionMatrix").innerHTML =
    evaluation.confusionMatrix.map((row, index) => `
      <tr>
        <td>${categories[index]}</td>
        ${row.map(value => `<td>${value}</td>`).join("")}
      </tr>
    `).join("");

  document.getElementById("classMetrics").innerHTML =
    evaluation.classMetrics.map(item => `
      <tr>
        <td>${escapeHtml(item.category)}</td>
        <td>${percent(item.precision)}</td>
        <td>${percent(item.recall)}</td>
        <td>${percent(item.f1)}</td>
      </tr>
    `).join("");
}


function renderPerformanceChart(students) {
  const chart = document.getElementById("performanceChart");
  const summary = document.getElementById("chartSummary");
  const selector = document.getElementById("metricSelect");

  if (!chart || !summary || !selector) return;

  const metrics = {
    attendance: { label: "Attendance", suffix: "%", max: 100 },
    marks: { label: "Marks", suffix: "", max: 100 },
    assignments: { label: "Assignments", suffix: "%", max: 100 },
    hours: { label: "Study hours", suffix: " hrs", max: 10 }
  };

  const selected = selector.value;
  const metric = metrics[selected];

  if (!students.length) {
    chart.innerHTML = '<p class="empty">No student records available.</p>';
    summary.textContent = "Add students to view performance analytics.";
    return;
  }

  const values = students.map(student => ({
    name: String(student.name),
    value: Number(student[selected])
  })).filter(item => Number.isFinite(item.value));

  if (!values.length) {
    chart.innerHTML = '<p class="empty">No valid data available.</p>';
    summary.textContent = "Performance data is unavailable.";
    return;
  }

  chart.innerHTML = values.map(item => {
    const width = Math.max(0, Math.min(100, item.value / metric.max * 100));

    return `
      <div class="performance-row">
        <span class="performance-name" title="${escapeHtml(item.name)}">
          ${escapeHtml(item.name)}
        </span>
        <div class="performance-track">
          <div class="performance-fill" style="width:${width}%"></div>
        </div>
        <strong>${item.value.toFixed(1)}${metric.suffix}</strong>
      </div>
    `;
  }).join("");

  const total = values.reduce((sum, item) => sum + item.value, 0);
  const avg = total / values.length;

  summary.textContent =
    `Average ${metric.label.toLowerCase()}: ${avg.toFixed(1)}${metric.suffix} across ${values.length} students.`;
}

function renderStudentTable(students) {
  const rows = document.getElementById("studentRows");

  rows.innerHTML = students.length
    ? students.map(student => `
        <tr>
          <td>${escapeHtml(student.id)}</td>
          <td>${escapeHtml(student.name)}</td>
          <td>${Number(student.attendance).toFixed(1)}%</td>
          <td>${Number(student.marks).toFixed(1)}</td>
          <td>${Number(student.assignments).toFixed(1)}%</td>
          <td>${Number(student.hours).toFixed(1)}</td>
          <td>${categoryBadge(Number(student.categoryIndex))}</td>
        </tr>
      `).join("")
    : `<tr>
        <td colspan="7" class="empty">
          No students match your search or selected risk category.
        </td>
      </tr>`;
}

function applyStudentFilters() {
  const searchInput = document.getElementById("studentSearch");
  const riskSelect = document.getElementById("riskFilter");

  if (!searchInput || !riskSelect) return;

  const searchText = searchInput.value.trim().toLowerCase();
  const selectedRisk = riskSelect.value;

  const filteredStudents = allStudents.filter(student => {
    const matchesSearch =
      String(student.name).toLowerCase().includes(searchText) ||
      String(student.id).toLowerCase().includes(searchText);

    const category = labels[Number(student.categoryIndex)];
    const matchesRisk =
      selectedRisk === "all" || category === selectedRisk;

    return matchesSearch && matchesRisk;
  });

  renderStudentTable(filteredStudents);
}

function renderAdvancedStats(students) {
  const setText = (id, value) => {
    const element = document.getElementById(id);
    if (element) element.textContent = value;
  };

  if (!students.length) {
    [
      "highestMarks", "lowestMarks", "highestAttendance",
      "avgAssignments", "avgStudyHours"
    ].forEach(id => setText(id, "—"));

    setText("highestMarksStudent", "No data");
    setText("lowestMarksStudent", "No data");
    setText("highestAttendanceStudent", "No data");
    return;
  }

  const highestMarks = students.reduce((best, student) =>
    Number(student.marks) > Number(best.marks) ? student : best
  );

  const lowestMarks = students.reduce((worst, student) =>
    Number(student.marks) < Number(worst.marks) ? student : worst
  );

  const highestAttendance = students.reduce((best, student) =>
    Number(student.attendance) > Number(best.attendance) ? student : best
  );

  setText("highestMarks", Number(highestMarks.marks).toFixed(1));
  setText("highestMarksStudent", String(highestMarks.name));

  setText("lowestMarks", Number(lowestMarks.marks).toFixed(1));
  setText("lowestMarksStudent", String(lowestMarks.name));

  setText(
    "highestAttendance",
    Number(highestAttendance.attendance).toFixed(1) + "%"
  );
  setText("highestAttendanceStudent", String(highestAttendance.name));

  const assignmentsAverage = average(students, "assignments");
  const hoursAverage = average(students, "hours");

  setText(
    "avgAssignments",
    assignmentsAverage === null ? "—" : assignmentsAverage.toFixed(1) + "%"
  );

  setText(
    "avgStudyHours",
    hoursAverage === null ? "—" : hoursAverage.toFixed(1) + " hrs"
  );
}

function render(students, model, evaluation) {
  document.getElementById("totalStudents").textContent = students.length;

  document.getElementById("recordCount").textContent =
    `${students.length} records`;

  const avgA = average(students, "attendance");
  const avgM = average(students, "marks");

  document.getElementById("avgAttendance").textContent =
    avgA === null ? "—" : `${avgA.toFixed(1)}%`;

  document.getElementById("avgMarks").textContent =
    avgM === null ? "—" : avgM.toFixed(1);

  // Predictions come directly from the C program.
  const counts = [0, 0, 0];

  students.forEach(student => {
    const category = Number(student.categoryIndex);

    if (category >= 0 && category <= 2) {
      counts[category]++;
    }
  });

  const max = Math.max(1, ...counts);

  document.getElementById("riskChart").innerHTML =
    students.length
      ? counts.map((n, i) => {
          const color = ["green", "amber", "red"][i];

          return `
            <div class="bar-row">
              <span>${labels[i]}</span>

              <div class="bar-track">
                <div class="bar-fill ${color}"
                     style="width:${(n / max) * 100}%">
                </div>
              </div>

              <strong>${n}</strong>
            </div>
          `;
        }).join("")
      : `<div class="empty">No student records yet.</div>`;

  allStudents = students;
  applyStudentFilters();

  renderAdvancedStats(students);
  renderPerformanceChart(students);

  renderModel(model);
  renderEvaluation(evaluation);
}

// Fetch data from the actual C program.
async function loadDashboard() {
  const response = await fetch("/api/dashboard");

  if (!response.ok) {
    throw new Error("Unable to load C model dashboard data.");
  }

  const data = await response.json();

  if (!data.model || !Array.isArray(data.students)) {
    throw new Error("Invalid dashboard data received from C.");
  }

  render(data.students, data.model, data.evaluation);
}

// Refresh button with visible feedback.
document.getElementById("refreshBtn").addEventListener("click", async () => {
  const button = document.getElementById("refreshBtn");

  if (button.disabled) return;

  const originalText = button.textContent;
  button.disabled = true;
  button.textContent = "Refreshing...";

  try {
    await loadDashboard();
    button.textContent = "Updated!";
  } catch (error) {
    console.error("Dashboard refresh failed:", error);
    button.textContent = "Refresh failed";
    alert(error.message);
  } finally {
    setTimeout(() => {
      button.disabled = false;
      button.textContent = originalText;
    }, 1500);
  }
});

// Update analytics when the selected metric changes.
document.getElementById("metricSelect").addEventListener("change", () => {
  loadDashboard().catch(error => console.error(error));
});

 // Student search and risk filter.
document.getElementById("studentSearch").addEventListener("input", applyStudentFilters);
document.getElementById("riskFilter").addEventListener("change", applyStudentFilters);

// Add student form.
document.getElementById("studentForm").addEventListener("submit", async event => {
  event.preventDefault();

  const formElement = event.currentTarget;
  const form = new FormData(formElement);
  const payload = Object.fromEntries(form.entries());

  for (const key of ["id", "attendance", "marks", "assignments", "hours"]) {
    payload[key] = Number(payload[key]);
  }

  const message = document.getElementById("formMessage");

  try {
    const response = await fetch("/api/students", {
      method: "POST",
      headers: {
        "Content-Type": "application/json"
      },
      body: JSON.stringify(payload)
    });

    const result = await response.json();

    if (!response.ok) {
      throw new Error(result.error || "Could not save student.");
    }

    if (result.prediction) {
      message.textContent =
        "Student saved successfully!\n" +
        "Predicted academic risk: " + result.prediction.category +
        "\n\nImprovement suggestions:\n- " +
        result.prediction.suggestions.join("\n- ");
    } else {
      message.textContent =
        result.message + "\n" +
        (result.warning || "Prediction unavailable.");
    }

    message.style.whiteSpace = "pre-line";

    formElement.reset();

    await loadDashboard();

  } catch (error) {
    message.textContent = error.message;
  }
});

// Sidebar active navigation highlighting.
const sidebarLinks = document.querySelectorAll(".sidebar-nav a");

function updateActiveNavigation() {
  const currentHash = window.location.hash || "#overview";

  sidebarLinks.forEach(link => {
    link.classList.toggle(
      "active",
      link.getAttribute("href") === currentHash
    );
  });
}

sidebarLinks.forEach(link => {
  link.addEventListener("click", () => {
    sidebarLinks.forEach(item => item.classList.remove("active"));
    link.classList.add("active");
  });
});

window.addEventListener("hashchange", updateActiveNavigation);
updateActiveNavigation();

// Initial dashboard loading.
loadDashboard().catch(error => {
  console.error(error);

  document.getElementById("studentRows").innerHTML = `
    <tr>
      <td colspan="7" class="empty">
        Could not connect to the C model. Please restart the server.
      </td>
    </tr>
  `;
});

