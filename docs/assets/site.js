// The site's two behaviors: the menu button on narrow screens, and the
// theme button, which goes from the system's theme to light to dark.

const sidebar = document.getElementById("menu");
const menuButton = document.querySelector(".menu-button");

function setMenu(open) {
  sidebar.classList.toggle("open", open);
  menuButton.setAttribute("aria-expanded", String(open));
}

menuButton.addEventListener("click", () => setMenu(!sidebar.classList.contains("open")));
document.addEventListener("keydown", (event) => {
  if (event.key === "Escape" && sidebar.classList.contains("open")) {
    setMenu(false);
    menuButton.focus();
  }
});
sidebar.addEventListener("click", (event) => {
  if (event.target.closest("a")) setMenu(false);
});

const themes = [
  { value: null, label: "Follow the system" },
  { value: "light", label: "Light" },
  { value: "dark", label: "Dark" },
];
const themeButton = document.querySelector(".theme-button");

function currentTheme() {
  return themes.findIndex((t) => t.value === (document.documentElement.dataset.theme || null));
}

function showTheme() {
  themeButton.querySelector("span").textContent = themes[currentTheme()].label;
}

themeButton.addEventListener("click", () => {
  const next = themes[(currentTheme() + 1) % themes.length];
  if (next.value) document.documentElement.dataset.theme = next.value;
  else delete document.documentElement.dataset.theme;
  try {
    if (next.value) localStorage.setItem("ipt-theme", next.value);
    else localStorage.removeItem("ipt-theme");
  } catch {
    // storage refused: the choice lasts for this page
  }
  showTheme();
});
showTheme();
