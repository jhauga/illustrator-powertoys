// Where the documentation and the repository live.

export const SITE = "https://jhauga.github.io/illustrator-powertoys/";
export const REPOSITORY = "https://github.com/jhauga/illustrator-powertoys";

// A module's page on the site, from its module.json "docs" slug.
export function docsUrl(slug) {
  if (typeof slug !== "string" || !/^[a-z0-9][a-z0-9-]*$/.test(slug)) return SITE;
  return `${SITE}${slug}`;
}
