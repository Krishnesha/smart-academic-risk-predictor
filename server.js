
const http = require("http");
const fs = require("fs");
const path = require("path");
const { execFile } = require("child_process");

const ROOT = __dirname;
const PUBLIC = path.join(ROOT, "public");
const DB = path.join(ROOT, "students.csv");
const PREDICTOR = path.join(ROOT, "predictor");
const PORT = Number(process.env.PORT) || 3000;
const READ_ONLY = process.env.DEMO_READ_ONLY === "true";

if (!fs.existsSync(DB)) {
  fs.writeFileSync(DB, "", "utf8");
}

function readStudents() {
  const raw = fs.readFileSync(DB, "utf8").trim();

  if (!raw) return [];

  return raw.split(/\r?\n/).filter(Boolean).map((line) => {
    const p = line.split(",");
    if (p.length !== 6) return null;

    const [id, name, attendance, marks, assignments, hours] = p;

    return {
      id: Number(id),
      name,
      attendance: Number(attendance),
      marks: Number(marks),
      assignments: Number(assignments),
      hours: Number(hours)
    };
  }).filter(Boolean);
}

function send(res, status, body, type = "application/json; charset=utf-8") {
  res.writeHead(status, {
    "Content-Type": type,
    "Cache-Control": "no-store"
  });

  res.end(
    type.startsWith("application/json")
      ? JSON.stringify(body)
      : body
  );
}

// Run the actual C prediction program.
function getDashboardData(callback) {
  execFile(
    PREDICTOR,
    ["--dashboard-json"],
    {
      cwd: ROOT,
      timeout: 10000,
      maxBuffer: 1024 * 1024
    },
    (error, stdout, stderr) => {
      if (error) {
        console.error("C predictor error:", error.message);
        if (stderr) console.error(stderr);

        return callback({
          error: "Could not run the C prediction program."
        });
      }

      try {
        const data = JSON.parse(stdout);
        callback(null, data);
      } catch (parseError) {
        console.error("JSON parsing error:", parseError.message);
        console.error("C program output:", stdout);

        callback({
          error: "The C program returned invalid JSON."
        });
      }
    }
  );
}

function serveStatic(req, res) {
  const pathname = new URL(
    req.url,
    `http://${req.headers.host}`
  ).pathname;

  const requested = pathname === "/" ? "/index.html" : pathname;
  const filePath = path.resolve(PUBLIC, "." + requested);

  if (!filePath.startsWith(PUBLIC + path.sep)) {
    return send(res, 403, { error: "Forbidden" });
  }

  fs.readFile(filePath, (err, data) => {
    if (err) {
      return send(res, 404, "Not found", "text/plain; charset=utf-8");
    }

    const ext = path.extname(filePath);

    const types = {
      ".html": "text/html; charset=utf-8",
      ".css": "text/css; charset=utf-8",
      ".js": "text/javascript; charset=utf-8"
    };

    send(
      res,
      200,
      data,
      types[ext] || "application/octet-stream"
    );
  });
}

const server = http.createServer((req, res) => {
  const pathname = new URL(
    req.url,
    `http://${req.headers.host}`
  ).pathname;

  // NEW: Data and predictions from the actual C model.
  if (pathname === "/api/dashboard" && req.method === "GET") {
    return getDashboardData((error, data) => {
      if (error) {
        return send(res, 500, error);
      }

      return send(res, 200, data);
    });
  }

  // Existing student list API.
  if (pathname === "/api/students" && req.method === "GET") {
    try {
      return send(res, 200, {
        students: readStudents()
      });
    } catch {
      return send(res, 500, {
        error: "Could not read students.csv"
      });
    }
  }

  // Existing student registration API.
  if (pathname === "/api/students" && req.method === "POST") {
    if (READ_ONLY) {
      return send(res, 403, {
        error: "This public demo is read-only. Student registration is disabled."
      });
    }
    let body = "";

    req.on("data", chunk => {
      body += chunk;

      if (body.length > 10000) {
        req.destroy();
      }
    });

    req.on("end", () => {
      try {
        const s = JSON.parse(body);
        const name = String(s.name || "").trim();

        const values = [
          s.attendance,
          s.marks,
          s.assignments,
          s.hours
        ].map(Number);

        if (
          !name ||
          name.includes(",") ||
          name.length > 49 ||
          !values.every(Number.isFinite) ||
          values[0] < 0 || values[0] > 100 ||
          values[1] < 0 || values[1] > 100 ||
          values[2] < 0 || values[2] > 100 ||
          values[3] < 0 || values[3] > 10
        ) {
          return send(res, 400, {
            error: "Enter a valid name and valid academic values."
          });
        }

        const students = readStudents();
        const id = Number(s.id);

        if (
          !Number.isInteger(id) ||
          id < 0 ||
          students.some(x => x.id === id)
        ) {
          return send(res, 400, {
            error: "Student ID must be a unique non-negative integer."
          });
        }

        const record = [
          id,
          name,
          ...values.map(v => v.toFixed(2))
        ].join(",") + "\n";

        fs.appendFileSync(DB, record, "utf8");

        getDashboardData((predictionError, data) => {
          if (predictionError) {
            return send(res, 201, {
              message: "Student saved successfully.",
              warning: "Student saved, but prediction could not be generated.",
              prediction: null
            });
          }

          const predictedStudent = data.students.find(
            student => Number(student.id) === id
          );

          if (!predictedStudent) {
            return send(res, 201, {
              message: "Student saved successfully.",
              warning: "Student saved, but prediction was unavailable.",
              prediction: null
            });
          }

          const suggestions = [];

          if (values[0] < 75)
            suggestions.push("Work towards improving attendance.");

          if (values[1] < 60)
            suggestions.push("Revise subjects regularly.");

          if (values[2] < 70)
            suggestions.push("Complete pending assignments.");

          if (values[3] < 3)
            suggestions.push("Follow a regular and balanced study schedule.");

          if (suggestions.length === 0)
            suggestions.push("Maintain your current study routine.");

          return send(res, 201, {
            message: "Student saved successfully.",
            student: {
              id,
              name,
              attendance: values[0],
              marks: values[1],
              assignments: values[2],
              hours: values[3]
            },
            prediction: {
              category: predictedStudent.predictedCategory,
              suggestions
            }
          });
        });

      } catch {
        return send(res, 400, {
          error: "Invalid request body."
        });
      }
    });

    return;
  }

  serveStatic(req, res);
});

server.listen(PORT, "0.0.0.0", () => {
  console.log(
    `Smart Academic Risk Predictor dashboard: http://localhost:${PORT}`
  );

  console.log(`Student database: ${DB}`);
  console.log(`C predictor: ${PREDICTOR}`);
});
