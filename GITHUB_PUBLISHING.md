# Publish this project on GitHub

This package is prepared for a normal GitHub repository and GitHub Pages site. The supplied ZIP did not contain Git history or a remote URL, so it cannot carry over the existing repository connection. These steps will publish the files from your computer.

## Before making the repository public

- The original project archive included an OTAA application key. That credential has been removed from this publishable copy. If it is a real or previously active key, revoke/replace it in your LoRaWAN network server before continuing.
- The source identifies FAB Controls Ltd. copyright, and the supplied project had no license. Confirm you have permission to publish the firmware. Without a license, GitHub does not grant others permission to reuse it. A private repository is an option while you confirm this.
- Set your own credentials in `src/secrets.h` only. That file is ignored by Git. Check the files shown by `git status` before committing; `src/secrets.h` must not appear.
- Review the transmit-power and regional radio settings described in the main README before operating the hardware.

## 1. Create the GitHub repository

1. Sign in to [GitHub](https://github.com/) using GitHub's normal sign-in flow. Do not put your account password in this project or in Git commands.
2. Choose **New repository**.
3. Use a repository name such as `Wurth_LoRaWAN-GPS`.
4. Choose **Private** until you have confirmed you can publish the source publicly. You can change visibility later.
5. Leave **Add a README**, **.gitignore**, and **license** unchecked because this package already contains a README and a Git ignore file.
6. Create the repository and copy its HTTPS or SSH clone address.

## 2. Put the package into your working folder

Download and extract `Wurth_LoRaWAN-GPS-GitHub.zip`. If you already have a local clone of the repository, copy the package contents into that clone and keep its existing `.git` folder. Otherwise, use the new empty project folder as your local working copy.

Open a terminal in the project root, the folder that contains `platformio.ini`.

### If you already have a local Git repository

Check which remote and branch you are using:

```bash
git remote -v
git branch --show-current
```

If the remote points to your intended GitHub repository, keep using it. If no remote is configured, add the repository address copied above:

```bash
git remote add origin https://github.com/Cubyte1/Wurth_LoRaWAN-GPS.git
```

If `origin` already exists but points elsewhere, don't overwrite it until you have confirmed the correct repository address.

### If you are starting from the extracted package

Initialize Git and add the remote. Replace the repository URL if you chose another name or an SSH address:

```bash
git init -b main
git remote add origin https://github.com/Cubyte1/Wurth_LoRaWAN-GPS.git
```

## 3. Commit and push

Create your local credentials file from the template if you need to build the firmware:

```bash
cp src/secrets.h.example src/secrets.h
```

Edit `src/secrets.h` with your own OTAA credentials, then check the pending files and push:

```bash
git status --short
git add -A
git status --short
git commit -m "Add Oceanus-I LoRaWAN GPS demo"
git push -u origin main
```

Confirm `src/secrets.h` is not listed in either status output. If the branch shown by `git branch --show-current` is not `main`, push that branch name instead. If you are using an existing repository, its default branch may also be named something other than `main`.

GitHub authentication is handled through the browser, SSH, or a credential manager. GitHub account passwords are not accepted as Git HTTPS passwords; if Git asks for authentication, use GitHub's documented sign-in or token flow rather than entering an account password in a command.

## 4. Turn on the project website with GitHub Pages

1. Open the repository on GitHub and select **Settings**.
2. In the left menu, select **Pages**.
3. Under **Build and deployment**, choose **Deploy from a branch**.
4. Select branch **main** (or the branch you pushed) and folder **/docs**.
5. Select **Save**. GitHub will build and publish the static site.
6. Return to **Settings → Pages** to see the published address. With the suggested repository name it should be `https://cubyte1.github.io/Wurth_LoRaWAN-GPS/`.

The site is plain HTML, CSS, and JavaScript in `docs/`; no Node installation or build command is required. After later edits, commit and push them to the selected branch and Pages will update.

## 5. Share the result

The GitHub repository contains the firmware and project notes. The GitHub Pages address serves the overview website. Keep the repository private until you have cleared the source's copyright and licensing status.
