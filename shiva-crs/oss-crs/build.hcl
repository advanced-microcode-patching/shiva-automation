group "default" {
  targets = ["shiva-crs"]
}

target "shiva-crs" {
  dockerfile = "Dockerfile"
  context    = "/home/elfmaster/git/shiva-automation/shiva-crs"
  tags       = ["shiva-crs:latest"]
}
